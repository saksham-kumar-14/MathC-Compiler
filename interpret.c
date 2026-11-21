#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "def.h"

enum { T_INT, T_RTL, T_FLT, T_CPX };

typedef struct {
    int t;
    union {
        long long i;
        double f;
        struct { long long n, d; } r;
        struct { double re, im; } c;
    } u;
} value;

static int tycode(char c){
    switch(c){
        case 'i': return T_INT;
        case 'r': return T_RTL;
        case 'f': return T_FLT;
        case 'c': return T_CPX;
    }
    return -1;
}

static const char* tyname(int t){
    static const char* n[] = {"int", "rtl", "flt", "cpx"};
    return n[t];
}

static void fail(int pc, const char* msg){
    fprintf(stderr, "*** Runtime error at quad %d (%s): %s\n", 1000 + pc, QT[pc].op, msg);
    exit(1);
}

static long long gcdll(long long a, long long b){
    if(a < 0) a = -a;
    if(b < 0) b = -b;
    while(b){ long long t = a % b; a = b; b = t; }
    return a;
}

static value mk_int(long long i){ value v; v.t = T_INT; v.u.i = i; return v; }
static value mk_flt(double f){ value v; v.t = T_FLT; v.u.f = f; return v; }
static value mk_cpx(double re, double im){ value v; v.t = T_CPX; v.u.c.re = re; v.u.c.im = im; return v; }
static value mk_rtl(long long n, long long d, int pc){
    if(d == 0) fail(pc, "rational with zero denominator");
    if(d < 0){ n = -n; d = -d; }
    long long g = gcdll(n, d);
    if(g > 1){ n /= g; d /= g; }
    value v; v.t = T_RTL; v.u.r.n = n; v.u.r.d = d; return v;
}

static value zero_of(int t){
    value v;
    memset(&v, 0, sizeof(v));
    v.t = t;
    if(t == T_RTL) v.u.r.d = 1;
    return v;
}

static double as_flt(value v){
    switch(v.t){
        case T_INT: return (double)v.u.i;
        case T_RTL: return (double)v.u.r.n / (double)v.u.r.d;
        case T_FLT: return v.u.f;
        default:    return v.u.c.re;
    }
}

static value conv(value v, int to, int pc){
    if(v.t == to) return v;
    switch(to){
        case T_INT:
            return mk_int(v.t == T_RTL ? v.u.r.n / v.u.r.d : (long long)as_flt(v));
        case T_RTL:
            if(v.t == T_INT) return mk_rtl(v.u.i, 1, pc);
            fail(pc, "cannot convert to rational");
            break;
        case T_FLT:
            return mk_flt(as_flt(v));
        case T_CPX:
            if(v.t == T_FLT || v.t == T_INT || v.t == T_RTL) return mk_cpx(as_flt(v), 0);
            break;
    }
    return v;
}

enum { K_ARITH, K_IREM, K_CONV, K_MKRTL, K_MKCPX, K_STR, K_GETARR, K_STRARR, K_JMP, K_CJMP };
enum { A_ADD, A_SUB, A_MUL, A_DIV };
enum { R_EQ, R_NE, R_LT, R_GT, R_LE, R_GE };

typedef struct {
    int kind;
    value c;
    int slot;
} operand;

typedef struct {
    int kind, ty, ty2, sub;
    operand a, b, r;
    int target;
} inst;

typedef struct {
    char* name;
    value v;
    value* arr;
    long narr, cap;
} cell;

static cell cells[MAXENT];
static int ncells = 0;
static inst prog[MAXENT];

static int slot_of(const char* name){
    for(int i = 0; i < ncells; ++i) if(!strcmp(cells[i].name, name)) return i;
    cells[ncells].name = strdup(name);
    cells[ncells].v.t = -1;
    cells[ncells].arr = NULL;
    cells[ncells].narr = cells[ncells].cap = 0;
    return ncells++;
}

static operand decode_operand(const char* s){
    operand o;
    memset(&o, 0, sizeof(o));
    if(s[0] == '\0') return o;
    if((s[0] >= '0' && s[0] <= '9') || s[0] == '.' || s[0] == '+' || s[0] == '-'){
        o.kind = 1;
        const char* p = s + (s[0] == '+' || s[0] == '-');
        int isint = (*p != '\0');
        for(; *p; ++p) if(*p < '0' || *p > '9') isint = 0;
        o.c = isint ? mk_int(atoll(s)) : mk_flt(atof(s));
        return o;
    }
    o.kind = 2;
    o.slot = slot_of(s);
    return o;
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

static void decode(int pc){
    quadentry* q = &QT[pc];
    inst* in = &prog[pc];
    const char* op = q->op;
    int n = strlen(op);
    memset(in, 0, sizeof(*in));
    in->a = decode_operand(q->arg1);
    in->b = decode_operand(q->arg2);
    in->r = decode_operand(q->result);

    int ty = tycode(op[0]);
    int sub = -1;
    if(!strcmp(op, "jmp")){
        in->kind = K_JMP;
    }else if(!strncmp(op, "jmp", 3) && n == 6 && tycode(op[3]) >= 0 && decode_rel(op + 4) >= 0){
        in->kind = K_CJMP; in->ty = tycode(op[3]); in->sub = decode_rel(op + 4);
    }else if(!strncmp(op, "jmp", 3) && n == 5 && decode_rel(op + 3) >= 0){
        in->kind = K_CJMP; in->ty = T_INT; in->sub = decode_rel(op + 3);
    }else if(!strcmp(op, "irem")){
        in->kind = K_IREM;
    }else if(!strcmp(op, "mkrtl")){
        in->kind = K_MKRTL;
    }else if(!strcmp(op, "mkcpx")){
        in->kind = K_MKCPX;
    }else if(!strcmp(op, "iset")){
        in->kind = K_STR; in->ty = T_INT;
    }else if(ty >= 0 && !strcmp(op + 1, "str")){
        in->kind = K_STR; in->ty = ty;
    }else if(ty >= 0 && !strcmp(op + 1, "getarr")){
        in->kind = K_GETARR; in->ty = ty;
    }else if(ty >= 0 && !strcmp(op + 1, "strarr")){
        in->kind = K_STRARR; in->ty = ty;
    }else if(ty >= 0 && (sub = !strcmp(op + 1, "add") ? A_ADD : !strcmp(op + 1, "sub") ? A_SUB :
                               !strcmp(op + 1, "mul") ? A_MUL : !strcmp(op + 1, "div") ? A_DIV : -1) >= 0){
        in->kind = K_ARITH; in->ty = ty; in->sub = sub;
    }else if(n == 7 && op[3] == '2'){
        static const char* names[] = {"int", "rtl", "flt", "cpx"};
        int from = -1, to = -1;
        for(int t = 0; t < 4; ++t){
            if(!strncmp(op, names[t], 3)) from = t;
            if(!strncmp(op + 4, names[t], 3)) to = t;
        }
        if(from < 0 || to < 0){
            fprintf(stderr, "*** Interpreter: unknown conversion '%s' at quad %d\n", op, 1000 + pc);
            exit(1);
        }
        in->kind = K_CONV; in->ty = from; in->ty2 = to;
    }else{
        fprintf(stderr, "*** Interpreter: unknown operation '%s' at quad %d\n", op, 1000 + pc);
        exit(1);
    }

    if(in->kind == K_JMP || in->kind == K_CJMP){
        in->target = jump_target(q);
        if(in->target < 0){
            fprintf(stderr, "*** Interpreter: unpatched jump at quad %d\n", 1000 + pc);
            exit(1);
        }
    }
}


static value get(int pc, operand o, int ty){
    value v;
    if(o.kind == 1) v = o.c;
    else if(o.kind == 2){
        v = cells[o.slot].v;
        if(v.t < 0) v = zero_of(ty);       /* read of a never-assigned name */
    }else{
        fail(pc, "missing operand");
        v = zero_of(ty);
    }
    return conv(v, ty, pc);
}

static void put(int pc, operand o, value v){
    if(o.kind != 2) fail(pc, "result is not a variable");
    cells[o.slot].v = v;
}

static value eval_arith(int pc, int ty, int sub, value a, value b){
    switch(ty){
        case T_INT:
            switch(sub){
                case A_ADD: return mk_int(a.u.i + b.u.i);
                case A_SUB: return mk_int(a.u.i - b.u.i);
                case A_MUL: return mk_int(a.u.i * b.u.i);
                default:
                    if(b.u.i == 0) fail(pc, "integer division by zero");
                    return mk_int(a.u.i / b.u.i);
            }
        case T_FLT:
            switch(sub){
                case A_ADD: return mk_flt(a.u.f + b.u.f);
                case A_SUB: return mk_flt(a.u.f - b.u.f);
                case A_MUL: return mk_flt(a.u.f * b.u.f);
                default:    return mk_flt(a.u.f / b.u.f);
            }
        case T_RTL: {
            long long n1 = a.u.r.n, d1 = a.u.r.d, n2 = b.u.r.n, d2 = b.u.r.d;
            switch(sub){
                case A_ADD: return mk_rtl(n1 * d2 + n2 * d1, d1 * d2, pc);
                case A_SUB: return mk_rtl(n1 * d2 - n2 * d1, d1 * d2, pc);
                case A_MUL: return mk_rtl(n1 * n2, d1 * d2, pc);
                default:
                    if(n2 == 0) fail(pc, "rational division by zero");
                    return mk_rtl(n1 * d2, d1 * n2, pc);
            }
        }
        default: {
            double ar = a.u.c.re, ai = a.u.c.im, br = b.u.c.re, bi = b.u.c.im;
            switch(sub){
                case A_ADD: return mk_cpx(ar + br, ai + bi);
                case A_SUB: return mk_cpx(ar - br, ai - bi);
                case A_MUL: return mk_cpx(ar * br - ai * bi, ar * bi + ai * br);
                default: {
                    double den = br * br + bi * bi;
                    if(den == 0) fail(pc, "complex division by zero");
                    return mk_cpx((ar * br + ai * bi) / den, (ai * br - ar * bi) / den);
                }
            }
        }
    }
}

static int compare(int pc, int ty, int rel, value a, value b){
    int c;   /* -1, 0, 1 ; for cpx, only equality is meaningful */
    switch(ty){
        case T_INT: c = a.u.i < b.u.i ? -1 : a.u.i > b.u.i; break;
        case T_FLT: c = a.u.f < b.u.f ? -1 : a.u.f > b.u.f; break;
        case T_RTL: {
            long long l = a.u.r.n * b.u.r.d, r = b.u.r.n * a.u.r.d;
            c = l < r ? -1 : l > r;
            break;
        }
        default:
            if(rel != R_EQ && rel != R_NE) fail(pc, "ordering comparison on complex values");
            c = !(a.u.c.re == b.u.c.re && a.u.c.im == b.u.c.im);
    }
    switch(rel){
        case R_EQ: return c == 0;
        case R_NE: return c != 0;
        case R_LT: return c < 0;
        case R_GT: return c > 0;
        case R_LE: return c <= 0;
        default:   return c >= 0;
    }
}

static int elem_width(int ty){
    return ty == T_INT ? 4 : ty == T_CPX ? 16 : 8;
}

static long elem_index(int pc, int ty, long long off){
    int w = elem_width(ty);
    if(off < 0 || off % w != 0) fail(pc, "bad array offset");
    if(off / w > 10000000) fail(pc, "array offset too large");
    return off / w;
}

#define STEP_LIMIT 200000000LL

void interp_run(){
    for(int i = 0; i < nquad; ++i) decode(i);

    long long steps = 0;
    int pc = 0;
    while(pc < nquad){
        if(++steps > STEP_LIMIT) fail(pc, "step limit exceeded (infinite loop?)");
        inst* in = &prog[pc];
        int next = pc + 1;
        switch(in->kind){
            case K_ARITH:
                put(pc, in->r, eval_arith(pc, in->ty, in->sub, get(pc, in->a, in->ty), get(pc, in->b, in->ty)));
                break;
            case K_IREM: {
                long long b = get(pc, in->b, T_INT).u.i;
                if(b == 0) fail(pc, "remainder by zero");
                put(pc, in->r, mk_int(get(pc, in->a, T_INT).u.i % b));
                break;
            }
            case K_CONV:
                put(pc, in->r, conv(get(pc, in->a, in->ty), in->ty2, pc));
                break;
            case K_MKRTL:
                put(pc, in->r, mk_rtl(get(pc, in->a, T_INT).u.i, get(pc, in->b, T_INT).u.i, pc));
                break;
            case K_MKCPX:
                put(pc, in->r, mk_cpx(get(pc, in->a, T_FLT).u.f, get(pc, in->b, T_FLT).u.f));
                break;
            case K_STR:
                put(pc, in->r, get(pc, in->a, in->ty));
                break;
            case K_GETARR: {
                if(in->a.kind != 2) fail(pc, "array operand is not a name");
                cell* c = &cells[in->a.slot];
                long idx = elem_index(pc, in->ty, get(pc, in->b, T_INT).u.i);
                put(pc, in->r, idx < c->narr ? conv(c->arr[idx], in->ty, pc) : zero_of(in->ty));
                break;
            }
            case K_STRARR: {
                if(in->r.kind != 2) fail(pc, "array operand is not a name");
                cell* c = &cells[in->r.slot];
                long idx = elem_index(pc, in->ty, get(pc, in->b, T_INT).u.i);
                if(idx >= c->cap){
                    long ncap = c->cap ? c->cap : 16;
                    while(ncap <= idx) ncap *= 2;
                    c->arr = realloc(c->arr, ncap * sizeof(value));
                    c->cap = ncap;
                }
                for(; c->narr <= idx; ++c->narr) c->arr[c->narr] = zero_of(in->ty);
                c->arr[idx] = get(pc, in->a, in->ty);
                break;
            }
            case K_JMP:
                next = in->target;
                break;
            case K_CJMP:
                if(compare(pc, in->ty, in->sub, get(pc, in->a, in->ty), get(pc, in->b, in->ty)))
                    next = in->target;
                break;
        }
        pc = next;
    }
}

static void print_value(value v){
    switch(v.t){
        case T_INT: printf("%lld", v.u.i); break;
        case T_RTL: printf("%lld//%lld", v.u.r.n, v.u.r.d); break;
        case T_FLT: printf("%g", v.u.f); break;
        default:    printf("%g@%g", v.u.c.re, v.u.c.im);
    }
}

void interp_dump(){
    for(int i = 0; i < nstentry; ++i){
        if(!ST[i].type) continue;
        int found = -1;
        for(int j = 0; j < ncells; ++j) if(!strcmp(cells[j].name, ST[i].name)) found = j;
        if(!strcmp(ST[i].type, "arr")){
            printf("%s[%s] = {", ST[i].name, ST[i].etype);
            if(found >= 0)
                for(long k = 0; k < cells[found].narr; ++k){
                    printf(k ? ", " : "");
                    print_value(cells[found].arr[k]);
                }
            printf("}\n");
        }else{
            printf("%s : %s = ", ST[i].name, ST[i].type);
            if(found >= 0 && cells[found].v.t >= 0) print_value(cells[found].v);
            else printf("(unset)");
            printf("\n");
        }
    }
}
