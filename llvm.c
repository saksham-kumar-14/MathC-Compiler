#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include "def.h"

/*
 * LLVM IR backend: quads -> textual .ll (opaque pointers, LLVM >= 15).
 *
 *   int -> i64   flt -> double   rtl -> { i64, i64 }   cpx -> { double, double }
 *
 * Every named operand (variable or temp) is an alloca, one per type it is used at;
 * `opt -passes=mem2reg` turns them into SSA. Rational arithmetic and the final
 * dump live in rt.c. Semantics follow interpret.c (the reference).
 */

#define ARRAY_CAP 1048576      /* elements per array (16 bytes each, zero-initialised) */

enum { T_INT, T_RTL, T_FLT, T_CPX };
enum { K_ARITH, K_IREM, K_CONV, K_MKRTL, K_MKCPX, K_STR, K_GETARR, K_STRARR, K_JMP, K_CJMP };
enum { A_ADD, A_SUB, A_MUL, A_DIV };
enum { R_EQ, R_NE, R_LT, R_GT, R_LE, R_GE };

static const char* IRT[4] = {"i64", "{ i64, i64 }", "double", "{ double, double }"};
static const char  SFX[4] = {'i', 'r', 'f', 'c'};

typedef struct {
    int kind;       /* 0 missing, 1 constant, 2 name */
    int isint;
    long long iv;
    double fv;
    int id;         /* cell id (K_GETARR/K_STRARR: array id for the array operand) */
} operand;

typedef struct {
    int kind, ty, ty2, sub, target;
    operand a, b, r;
} inst;

typedef struct {
    char* name;
    int used[4];
    int inst;       /* name is in the symbol table: track its last-written type for the dump */
} cell;

static cell cells[MAXENT];
static int ncells;
static char* arrs[MAXENT];
static int narrs;
static inst prog[MAXENT];
static int lblock[MAXENT];      /* quad index -> block id */

static FILE* out;
static int nreg, nlabel;

static void die(int pc, const char* msg){
    fprintf(stderr, "*** LLVM backend: quad %d (%s): %s\n", 1000 + pc, QT[pc].op, msg);
    exit(1);
}

static int tycode(char c){
    switch(c){
        case 'i': return T_INT;
        case 'r': return T_RTL;
        case 'f': return T_FLT;
        case 'c': return T_CPX;
    }
    return -1;
}

static int decode_rel(const char* s){
    if(!strcmp(s, "eq")) return R_EQ;
    if(!strcmp(s, "ne")) return R_NE;
    if(!strcmp(s, "lt")) return R_LT;
    if(!strcmp(s, "gt")) return R_GT;
    if(!strcmp(s, "le")) return R_LE;
    if(!strcmp(s, "ge")) return R_GE;
    return -1;
}

/* ---------------- analysis: decode quads, register cells and arrays ---------------- */

static int cell_of(const char* name, int ty){
    int i;
    for(i = 0; i < ncells; ++i) if(!strcmp(cells[i].name, name)) break;
    if(i == ncells){
        cells[i].name = strdup(name);
        cells[i].inst = stsearch((char*)name) >= 0;
        ++ncells;
    }
    cells[i].used[ty] = 1;
    return i;
}

static int arr_of(const char* name){
    int i;
    for(i = 0; i < narrs; ++i) if(!strcmp(arrs[i], name)) return i;
    arrs[narrs] = strdup(name);
    return narrs++;
}

/* ty >= 0: a scalar operand read or written as ty; ty < 0: array name */
static operand decode_operand(int pc, const char* s, int ty){
    operand o;
    memset(&o, 0, sizeof(o));
    if(s[0] == '\0') return o;
    if(ty < 0){
        o.kind = 2;
        o.id = arr_of(s);
        return o;
    }
    if((s[0] >= '0' && s[0] <= '9') || s[0] == '.' || s[0] == '+' || s[0] == '-'){
        o.kind = 1;
        const char* p = s + (s[0] == '+' || s[0] == '-');
        o.isint = (*p != '\0');
        for(; *p; ++p) if(*p < '0' || *p > '9') o.isint = 0;
        if(o.isint) o.iv = atoll(s); else o.fv = atof(s);
        return o;
    }
    o.kind = 2;
    o.id = cell_of(s, ty);
    (void)pc;
    return o;
}

static void decode(int pc){
    quadentry* q = &QT[pc];
    inst* in = &prog[pc];
    const char* op = q->op;
    int n = strlen(op);
    int ty = tycode(op[0]);
    int sub = -1;
    int ta = -1, tb = -1, tr = -1;      /* types the operands are accessed at */
    memset(in, 0, sizeof(*in));

    if(!strcmp(op, "jmp")){
        in->kind = K_JMP;
    }else if(!strncmp(op, "jmp", 3) && n == 6 && tycode(op[3]) >= 0 && decode_rel(op + 4) >= 0){
        in->kind = K_CJMP; in->ty = tycode(op[3]); in->sub = decode_rel(op + 4);
        ta = tb = in->ty;
    }else if(!strncmp(op, "jmp", 3) && n == 5 && decode_rel(op + 3) >= 0){
        in->kind = K_CJMP; in->ty = T_INT; in->sub = decode_rel(op + 3);
        ta = tb = T_INT;
    }else if(!strcmp(op, "irem")){
        in->kind = K_IREM; ta = tb = tr = T_INT;
    }else if(!strcmp(op, "mkrtl")){
        in->kind = K_MKRTL; ta = tb = T_INT; tr = T_RTL;
    }else if(!strcmp(op, "mkcpx")){
        in->kind = K_MKCPX; ta = tb = T_FLT; tr = T_CPX;
    }else if(!strcmp(op, "iset")){
        in->kind = K_STR; in->ty = T_INT; ta = tr = T_INT;
    }else if(ty >= 0 && !strcmp(op + 1, "str")){
        in->kind = K_STR; in->ty = ty; ta = tr = ty;
    }else if(ty >= 0 && !strcmp(op + 1, "getarr")){
        in->kind = K_GETARR; in->ty = ty; tb = T_INT; tr = ty;
    }else if(ty >= 0 && !strcmp(op + 1, "strarr")){
        in->kind = K_STRARR; in->ty = ty; ta = ty; tb = T_INT;
    }else if(ty >= 0 && (sub = !strcmp(op + 1, "add") ? A_ADD : !strcmp(op + 1, "sub") ? A_SUB :
                               !strcmp(op + 1, "mul") ? A_MUL : !strcmp(op + 1, "div") ? A_DIV : -1) >= 0){
        in->kind = K_ARITH; in->ty = ty; in->sub = sub; ta = tb = tr = ty;
    }else if(n == 7 && op[3] == '2'){
        static const char* names[] = {"int", "rtl", "flt", "cpx"};
        int from = -1, to = -1;
        for(int t = 0; t < 4; ++t){
            if(!strncmp(op, names[t], 3)) from = t;
            if(!strncmp(op + 4, names[t], 3)) to = t;
        }
        if(from < 0 || to < 0) die(pc, "unknown conversion");
        in->kind = K_CONV; in->ty = from; in->ty2 = to; ta = from; tr = to;
    }else{
        die(pc, "unknown operation");
    }

    /* array ops: the array operand is a name, not a scalar */
    if(in->kind == K_GETARR){
        in->a = decode_operand(pc, q->arg1, -1);
        in->b = decode_operand(pc, q->arg2, tb);
        in->r = decode_operand(pc, q->result, tr);
    }else if(in->kind == K_STRARR){
        in->a = decode_operand(pc, q->arg1, ta);
        in->b = decode_operand(pc, q->arg2, tb);
        in->r = decode_operand(pc, q->result, -1);
    }else if(in->kind == K_JMP || in->kind == K_CJMP){
        if(in->kind == K_CJMP){
            in->a = decode_operand(pc, q->arg1, ta);
            in->b = decode_operand(pc, q->arg2, tb);
        }
        in->target = jump_target(q);
        if(in->target < 0) die(pc, "unpatched jump");
    }else{
        in->a = decode_operand(pc, q->arg1, ta);
        in->b = decode_operand(pc, q->arg2, tb);
        in->r = decode_operand(pc, q->result, tr);
    }
}

/* ---------------- emission helpers ---------------- */

typedef struct { char s[160]; } val;

static val V(const char* fmt, ...){
    val v;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(v.s, sizeof(v.s), fmt, ap);
    va_end(ap);
    return v;
}

static void emit(const char* fmt, ...){
    va_list ap;
    fputs("  ", out);
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);
    fputc('\n', out);
}

static val reg(){ return V("%%r%d", nreg++); }

static char* strs[MAXENT];
static int nstrs;

/* interned string constant; returns its global name */
static val strconst(const char* s){
    int i;
    for(i = 0; i < nstrs; ++i) if(!strcmp(strs[i], s)) break;
    if(i == nstrs) strs[nstrs++] = strdup(s);
    return V("@.str.%d", i);
}

static val hexd(double d){
    uint64_t u;
    memcpy(&u, &d, sizeof(u));
    return V("0x%016llX", (unsigned long long)u);
}

static val zero_of(int ty){
    switch(ty){
        case T_INT: return V("0");
        case T_RTL: return V("{ i64 0, i64 1 }");
        case T_FLT: return V("0x0000000000000000");
        default:    return V("{ double 0x0000000000000000, double 0x0000000000000000 }");
    }
}

static val konst(int pc, operand o, int ty){
    double f = o.isint ? (double)o.iv : o.fv;
    switch(ty){
        case T_INT: return V("%lld", o.isint ? o.iv : (long long)o.fv);
        case T_FLT: return hexd(f);
        case T_RTL:
            if(!o.isint) die(pc, "cannot convert to rational");
            return V("{ i64 %lld, i64 1 }", o.iv);
        default: {
            val re = hexd(f), im = hexd(0);
            return V("{ double %s, double %s }", re.s, im.s);
        }
    }
}

static val get(int pc, operand o, int ty){
    if(o.kind == 1) return konst(pc, o, ty);
    if(o.kind != 2) die(pc, "missing operand");
    val r = reg();
    emit("%s = load %s, ptr %%c%d.%c", r.s, IRT[ty], o.id, SFX[ty]);
    return r;
}

static void put(int pc, operand o, int ty, val v){
    if(o.kind != 2) die(pc, "result is not a variable");
    emit("store %s %s, ptr %%c%d.%c", IRT[ty], v.s, o.id, SFX[ty]);
    if(cells[o.id].inst) emit("store i32 %d, ptr %%k%d", ty, o.id);
}

static val bin(const char* ins, const char* t, val a, val b){
    val r = reg();
    emit("%s = %s %s %s, %s", r.s, ins, t, a.s, b.s);
    return r;
}

static val ext(int ty, val v, int i){
    val r = reg();
    emit("%s = extractvalue %s %s, %d", r.s, IRT[ty], v.s, i);
    return r;
}

static val pair(int ty, val a, val b){
    const char* et = ty == T_RTL ? "i64" : "double";
    val t0 = reg(), t1 = reg();
    emit("%s = insertvalue %s undef, %s %s, 0", t0.s, IRT[ty], et, a.s);
    emit("%s = insertvalue %s %s, %s %s, 1", t1.s, IRT[ty], t0.s, et, b.s);
    return t1;
}

/* branch to a failure block when cond holds; msg is a ptr-valued expression */
static void fail_if(int pc, val cond, const char* msg){
    int n = nlabel++;
    val op = strconst(QT[pc].op);
    emit("br i1 %s, label %%fail%d, label %%cont%d", cond.s, n, n);
    fprintf(out, "fail%d:\n", n);
    emit("call void @rt_fail(i32 %d, ptr %s, ptr %s)", 1000 + pc, op.s, msg);
    emit("unreachable");
    fprintf(out, "cont%d:\n", n);
}

/* unconditional failure; execution "continues" in a dead block so the IR stays well-formed */
static void fail_always(int pc, const char* msg){
    val op = strconst(QT[pc].op), m = strconst(msg);
    emit("call void @rt_fail(i32 %d, ptr %s, ptr %s)", 1000 + pc, op.s, m.s);
    emit("unreachable");
    fprintf(out, "dead%d:\n", nlabel++);
}

static val as_flt(val v, int from){
    switch(from){
        case T_INT: { val r = reg(); emit("%s = sitofp i64 %s to double", r.s, v.s); return r; }
        case T_RTL: {
            val n = ext(T_RTL, v, 0), d = ext(T_RTL, v, 1);
            val fn = reg(), fd = reg();
            emit("%s = sitofp i64 %s to double", fn.s, n.s);
            emit("%s = sitofp i64 %s to double", fd.s, d.s);
            return bin("fdiv", "double", fn, fd);
        }
        case T_FLT: return v;
        default:    return ext(T_CPX, v, 0);
    }
}

static val conv(int pc, int from, int to, val v){
    if(from == to) return v;
    switch(to){
        case T_INT:
            if(from == T_RTL){
                val n = ext(T_RTL, v, 0), d = ext(T_RTL, v, 1);
                return bin("sdiv", "i64", n, d);
            }else{
                val f = as_flt(v, from), r = reg();
                emit("%s = fptosi double %s to i64", r.s, f.s);
                return r;
            }
        case T_FLT:
            return as_flt(v, from);
        case T_RTL:
            if(from == T_INT) return pair(T_RTL, v, V("1"));
            fail_always(pc, "cannot convert to rational");
            return zero_of(T_RTL);
        default:
            return pair(T_CPX, as_flt(v, from), hexd(0));
    }
}

static val gen_arith(int pc, int ty, int sub, val a, val b){
    static const char* iop[] = {"add", "sub", "mul", "sdiv"};
    static const char* fop[] = {"fadd", "fsub", "fmul", "fdiv"};
    static const char* rop[] = {"rt_rtl_add", "rt_rtl_sub", "rt_rtl_mul", "rt_rtl_div"};
    switch(ty){
        case T_INT:
            if(sub == A_DIV){
                val z = reg();
                emit("%s = icmp eq i64 %s, 0", z.s, b.s);
                fail_if(pc, z, strconst("integer division by zero").s);
            }
            return bin(iop[sub], "i64", a, b);
        case T_FLT:
            return bin(fop[sub], "double", a, b);
        case T_RTL: {
            val n1 = ext(T_RTL, a, 0), d1 = ext(T_RTL, a, 1), n2 = ext(T_RTL, b, 0), d2 = ext(T_RTL, b, 1);
            val r = reg();
            emit("call void @%s(i32 %d, i64 %s, i64 %s, i64 %s, i64 %s, ptr %%scratch)",
                 rop[sub], 1000 + pc, n1.s, d1.s, n2.s, d2.s);
            emit("%s = load { i64, i64 }, ptr %%scratch", r.s);
            return r;
        }
        default: {
            val ar = ext(T_CPX, a, 0), ai = ext(T_CPX, a, 1), br = ext(T_CPX, b, 0), bi = ext(T_CPX, b, 1);
            val re, im;
            switch(sub){
                case A_ADD:
                    re = bin("fadd", "double", ar, br); im = bin("fadd", "double", ai, bi);
                    break;
                case A_SUB:
                    re = bin("fsub", "double", ar, br); im = bin("fsub", "double", ai, bi);
                    break;
                case A_MUL:
                    re = bin("fsub", "double", bin("fmul", "double", ar, br), bin("fmul", "double", ai, bi));
                    im = bin("fadd", "double", bin("fmul", "double", ar, bi), bin("fmul", "double", ai, br));
                    break;
                default: {
                    val den = bin("fadd", "double", bin("fmul", "double", br, br), bin("fmul", "double", bi, bi));
                    val z = reg();
                    emit("%s = fcmp oeq double %s, 0x0000000000000000", z.s, den.s);
                    fail_if(pc, z, strconst("complex division by zero").s);
                    re = bin("fdiv", "double",
                             bin("fadd", "double", bin("fmul", "double", ar, br), bin("fmul", "double", ai, bi)), den);
                    im = bin("fdiv", "double",
                             bin("fsub", "double", bin("fmul", "double", ai, br), bin("fmul", "double", ar, bi)), den);
                }
            }
            return pair(T_CPX, re, im);
        }
    }
}

/* returns an i1 */
static val compare(int pc, int ty, int rel, val a, val b){
    static const char* ip[] = {"eq", "ne", "slt", "sgt", "sle", "sge"};
    /* NaN behaves like "equal" here, as in interp_run's three-way compare */
    static const char* fp[] = {"ueq", "one", "olt", "ogt", "ule", "uge"};
    val r = reg();
    switch(ty){
        case T_INT:
            emit("%s = icmp %s i64 %s, %s", r.s, ip[rel], a.s, b.s);
            return r;
        case T_FLT:
            emit("%s = fcmp %s double %s, %s", r.s, fp[rel], a.s, b.s);
            return r;
        case T_RTL: {
            val n1 = ext(T_RTL, a, 0), d1 = ext(T_RTL, a, 1), n2 = ext(T_RTL, b, 0), d2 = ext(T_RTL, b, 1);
            val l = bin("mul", "i64", n1, d2), rr = bin("mul", "i64", n2, d1);
            emit("%s = icmp %s i64 %s, %s", r.s, ip[rel], l.s, rr.s);
            return r;
        }
        default: {
            if(rel != R_EQ && rel != R_NE){
                fail_always(pc, "ordering comparison on complex values");
                return V("false");
            }
            val e1 = reg(), e2 = reg();
            emit("%s = fcmp oeq double %s, %s", e1.s, ext(T_CPX, a, 0).s, ext(T_CPX, b, 0).s);
            emit("%s = fcmp oeq double %s, %s", e2.s, ext(T_CPX, a, 1).s, ext(T_CPX, b, 1).s);
            val both = bin("and", "i1", e1, e2);
            if(rel == R_EQ) return both;
            return bin("xor", "i1", both, V("true"));
        }
    }
}

static int elem_width(int ty){
    return ty == T_INT ? 4 : ty == T_CPX ? 16 : 8;
}

/* byte offset -> checked element index, then pointer to the 16-byte cell */
static val elem_ptr(int pc, int arr, int ty, val off, val* idxout){
    int w = elem_width(ty);
    val neg = reg(), rem = bin("srem", "i64", off, V("%d", w)), unal = reg();
    emit("%s = icmp slt i64 %s, 0", neg.s, off.s);
    emit("%s = icmp ne i64 %s, 0", unal.s, rem.s);
    val bad = bin("or", "i1", neg, unal);
    val idx = bin("sdiv", "i64", off, V("%d", w));
    val big = reg();
    emit("%s = icmp uge i64 %s, %d", big.s, idx.s, ARRAY_CAP);
    val any = bin("or", "i1", bad, big);
    val msg = reg();
    emit("%s = select i1 %s, ptr %s, ptr %s", msg.s, bad.s,
         strconst("bad array offset").s, strconst("array offset too large").s);
    fail_if(pc, any, msg.s);
    val p = reg();
    emit("%s = getelementptr [%d x [2 x i64]], ptr @arr.%d, i64 0, i64 %s", p.s, ARRAY_CAP, arr, idx.s);
    *idxout = idx;
    return p;
}

static void label_of(char* buf, int target){
    if(target >= nquad) strcpy(buf, "exit");
    else sprintf(buf, "bb%d", lblock[target]);
}

/* ---------------- per-quad code generation ---------------- */

static void gen(int pc){
    inst* in = &prog[pc];
    switch(in->kind){
        case K_ARITH: {
            val a = get(pc, in->a, in->ty), b = get(pc, in->b, in->ty);
            put(pc, in->r, in->ty, gen_arith(pc, in->ty, in->sub, a, b));
            break;
        }
        case K_IREM: {
            val a = get(pc, in->a, T_INT), b = get(pc, in->b, T_INT), z = reg();
            emit("%s = icmp eq i64 %s, 0", z.s, b.s);
            fail_if(pc, z, strconst("remainder by zero").s);
            put(pc, in->r, T_INT, bin("srem", "i64", a, b));
            break;
        }
        case K_CONV:
            put(pc, in->r, in->ty2, conv(pc, in->ty, in->ty2, get(pc, in->a, in->ty)));
            break;
        case K_MKRTL: {
            val n = get(pc, in->a, T_INT), d = get(pc, in->b, T_INT), r = reg();
            emit("call void @rt_mkrtl(i32 %d, i64 %s, i64 %s, ptr %%scratch)", 1000 + pc, n.s, d.s);
            emit("%s = load { i64, i64 }, ptr %%scratch", r.s);
            put(pc, in->r, T_RTL, r);
            break;
        }
        case K_MKCPX: {
            val re = get(pc, in->a, T_FLT), im = get(pc, in->b, T_FLT);
            put(pc, in->r, T_CPX, pair(T_CPX, re, im));
            break;
        }
        case K_STR:
            put(pc, in->r, in->ty, get(pc, in->a, in->ty));
            break;
        case K_GETARR: {
            val idx, p = elem_ptr(pc, in->a.id, in->ty, get(pc, in->b, T_INT), &idx);
            val v = reg();
            emit("%s = load %s, ptr %s", v.s, IRT[in->ty], p.s);
            if(in->ty == T_RTL){            /* untouched cell is 0/0 in memory, 0/1 as a value */
                val n = ext(T_RTL, v, 0), d = ext(T_RTL, v, 1), z = reg(), d1 = reg();
                emit("%s = icmp eq i64 %s, 0", z.s, d.s);
                emit("%s = select i1 %s, i64 1, i64 %s", d1.s, z.s, d.s);
                v = pair(T_RTL, n, d1);
            }
            put(pc, in->r, in->ty, v);
            break;
        }
        case K_STRARR: {
            val v = get(pc, in->a, in->ty), idx;
            val p = elem_ptr(pc, in->r.id, in->ty, get(pc, in->b, T_INT), &idx);
            emit("store %s %s, ptr %s", IRT[in->ty], v.s, p.s);
            val n = reg(), end = bin("add", "i64", idx, V("1")), gt = reg(), m = reg();
            emit("%s = load i64, ptr %%n%d", n.s, in->r.id);
            emit("%s = icmp sgt i64 %s, %s", gt.s, end.s, n.s);
            emit("%s = select i1 %s, i64 %s, i64 %s", m.s, gt.s, end.s, n.s);
            emit("store i64 %s, ptr %%n%d", m.s, in->r.id);
            break;
        }
        default:
            break;
    }
}

static void gen_dump(){
    for(int i = 0; i < nstentry; ++i){
        if(!ST[i].type) continue;
        val name = strconst(ST[i].name), type = strconst(ST[i].type);
        if(!strcmp(ST[i].type, "arr")){
            int a;
            for(a = 0; a < narrs; ++a) if(!strcmp(arrs[a], ST[i].name)) break;
            val et = strconst(ST[i].etype);
            int code = tycode(ST[i].etype[0]);
            if(a == narrs){
                emit("call void @rt_dump_array(ptr %s, ptr %s, ptr null, i64 0, i32 %d)", name.s, et.s, code);
            }else{
                val n = reg();
                emit("%s = load i64, ptr %%n%d", n.s, a);
                emit("call void @rt_dump_array(ptr %s, ptr %s, ptr @arr.%d, i64 %s, i32 %d)",
                     name.s, et.s, a, n.s, code);
            }
        }else{
            int c;
            for(c = 0; c < ncells; ++c) if(!strcmp(cells[c].name, ST[i].name)) break;
            if(c == ncells){
                emit("call void @rt_dump_scalar(ptr %s, ptr %s, i32 -1, i64 0, i64 0, i64 1, double 0.0, double 0.0, double 0.0)",
                     name.s, type.s);
                continue;
            }
            val k = reg(), vi = V("0"), rn = V("0"), rd = V("1"), vf = V("0x0000000000000000");
            val vcr = V("0x0000000000000000"), vci = V("0x0000000000000000");
            emit("%s = load i32, ptr %%k%d", k.s, c);
            if(cells[c].used[T_INT]){ vi = reg(); emit("%s = load i64, ptr %%c%d.i", vi.s, c); }
            if(cells[c].used[T_RTL]){
                val v = reg(); emit("%s = load { i64, i64 }, ptr %%c%d.r", v.s, c);
                rn = ext(T_RTL, v, 0); rd = ext(T_RTL, v, 1);
            }
            if(cells[c].used[T_FLT]){ vf = reg(); emit("%s = load double, ptr %%c%d.f", vf.s, c); }
            if(cells[c].used[T_CPX]){
                val v = reg(); emit("%s = load { double, double }, ptr %%c%d.c", v.s, c);
                vcr = ext(T_CPX, v, 0); vci = ext(T_CPX, v, 1);
            }
            emit("call void @rt_dump_scalar(ptr %s, ptr %s, i32 %s, i64 %s, i64 %s, i64 %s, double %s, double %s, double %s)",
                 name.s, type.s, k.s, vi.s, rn.s, rd.s, vf.s, vcr.s, vci.s);
        }
    }
}

static void emit_string(int i){
    const char* s = strs[i];
    fprintf(out, "@.str.%d = private unnamed_addr constant [%d x i8] c\"", i, (int)strlen(s) + 1);
    for(; *s; ++s){
        if(*s >= 32 && *s < 127 && *s != '"' && *s != '\\') fputc(*s, out);
        else fprintf(out, "\\%02X", (unsigned char)*s);
    }
    fprintf(out, "\\00\"\n");
}

void emit_llvm(FILE* f){
    out = f;
    nreg = nlabel = 0;
    ncells = narrs = nstrs = 0;

    for(int i = 0; i < nquad; ++i) decode(i);
    for(int b = 0; b < nblock; ++b)
        for(int i = BB[b].start; i <= BB[b].end; ++i) lblock[i] = b;

    fprintf(out, "; generated by MathC (-llvm)\n");
    fprintf(out, "declare void @rt_fail(i32, ptr, ptr) noreturn\n");
    fprintf(out, "declare void @rt_mkrtl(i32, i64, i64, ptr)\n");
    fprintf(out, "declare void @rt_rtl_add(i32, i64, i64, i64, i64, ptr)\n");
    fprintf(out, "declare void @rt_rtl_sub(i32, i64, i64, i64, i64, ptr)\n");
    fprintf(out, "declare void @rt_rtl_mul(i32, i64, i64, i64, i64, ptr)\n");
    fprintf(out, "declare void @rt_rtl_div(i32, i64, i64, i64, i64, ptr)\n");
    fprintf(out, "declare void @rt_dump_scalar(ptr, ptr, i32, i64, i64, i64, double, double, double)\n");
    fprintf(out, "declare void @rt_dump_array(ptr, ptr, ptr, i64, i32)\n\n");

    fprintf(out, "define i32 @main() {\nentry:\n");
    emit("%%scratch = alloca { i64, i64 }");
    for(int c = 0; c < ncells; ++c){
        for(int t = 0; t < 4; ++t){
            if(!cells[c].used[t]) continue;
            val z = zero_of(t);
            emit("%%c%d.%c = alloca %s", c, SFX[t], IRT[t]);
            emit("store %s %s, ptr %%c%d.%c", IRT[t], z.s, c, SFX[t]);
        }
        if(cells[c].inst){
            emit("%%k%d = alloca i32", c);
            emit("store i32 -1, ptr %%k%d", c);
        }
    }
    for(int a = 0; a < narrs; ++a){
        emit("%%n%d = alloca i64", a);
        emit("store i64 0, ptr %%n%d", a);
    }
    emit("br label %%%s", nblock ? "bb0" : "exit");

    for(int b = 0; b < nblock; ++b){
        fprintf(out, "bb%d:\n", b);
        int terminated = 0;
        for(int i = BB[b].start; i <= BB[b].end; ++i){
            inst* in = &prog[i];
            char lt[32], lf[32];
            if(in->kind == K_JMP){
                label_of(lt, in->target);
                emit("br label %%%s", lt);
                terminated = 1;
            }else if(in->kind == K_CJMP){
                val a = get(i, in->a, in->ty), c = get(i, in->b, in->ty);
                val cond = compare(i, in->ty, in->sub, a, c);
                label_of(lt, in->target);
                label_of(lf, i + 1);
                emit("br i1 %s, label %%%s, label %%%s", cond.s, lt, lf);
                terminated = 1;
            }else{
                gen(i);
            }
        }
        if(!terminated){
            char lf[32];
            label_of(lf, BB[b].end + 1);
            emit("br label %%%s", lf);
        }
    }

    fprintf(out, "exit:\n");
    gen_dump();
    emit("ret i32 0");
    fprintf(out, "}\n\n");

    for(int i = 0; i < nstrs; ++i) emit_string(i);
    for(int a = 0; a < narrs; ++a)
        fprintf(out, "@arr.%d = internal global [%d x [2 x i64]] zeroinitializer, align 16\n", a, ARRAY_CAP);
}
