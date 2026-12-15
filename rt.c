#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

enum { T_INT, T_RTL, T_FLT, T_CPX };

void rt_fail(int pc, const char* op, const char* msg){
    fprintf(stderr, "*** Runtime error at quad %d (%s): %s\n", pc, op, msg);
    exit(1);
}

static ll gcdll(ll a, ll b){
    if(a < 0) a = -a;
    if(b < 0) b = -b;
    while(b){ ll t = a % b; a = b; b = t; }
    return a;
}

static void mk(int pc, const char* op, ll n, ll d, ll* out){
    if(d == 0) rt_fail(pc, op, "rational with zero denominator");
    if(d < 0){ n = -n; d = -d; }
    ll g = gcdll(n, d);
    if(g > 1){ n /= g; d /= g; }
    out[0] = n;
    out[1] = d;
}

void rt_mkrtl(int pc, ll n, ll d, ll* out){
    mk(pc, "mkrtl", n, d, out);
}

void rt_rtl_add(int pc, ll n1, ll d1, ll n2, ll d2, ll* out){
    mk(pc, "radd", n1 * d2 + n2 * d1, d1 * d2, out);
}

void rt_rtl_sub(int pc, ll n1, ll d1, ll n2, ll d2, ll* out){
    mk(pc, "rsub", n1 * d2 - n2 * d1, d1 * d2, out);
}

void rt_rtl_mul(int pc, ll n1, ll d1, ll n2, ll d2, ll* out){
    mk(pc, "rmul", n1 * n2, d1 * d2, out);
}

void rt_rtl_div(int pc, ll n1, ll d1, ll n2, ll d2, ll* out){
    if(n2 == 0) rt_fail(pc, "rdiv", "rational division by zero");
    mk(pc, "rdiv", n1 * d2, d1 * n2, out);
}

static void print_rtl(ll n, ll d){
    if(d == 0) d = 1;
    printf("%lld//%lld", n, d);
}

void rt_dump_scalar(const char* name, const char* type, int kind, ll i, ll rn, ll rd,
                    double f, double re, double im){
    printf("%s : %s = ", name, type);
    switch(kind){
        case T_INT: printf("%lld", i); break;
        case T_RTL: print_rtl(rn, rd); break;
        case T_FLT: printf("%g", f); break;
        case T_CPX: printf("%g@%g", re, im); break;
        default:    printf("(unset)");
    }
    printf("\n");
}

void rt_dump_array(const char* name, const char* etype, const void* base, ll narr, int kind){
    printf("%s[%s] = {", name, etype);
    for(ll k = 0; k < narr; ++k){
        const ll* c = (const ll*)base + 2 * k;
        printf(k ? ", " : "");
        switch(kind){
            case T_INT: printf("%lld", c[0]); break;
            case T_RTL: print_rtl(c[0], c[1]); break;
            case T_FLT: printf("%g", ((const double*)c)[0]); break;
            default:    printf("%g@%g", ((const double*)c)[0], ((const double*)c)[1]);
        }
    }
    printf("}\n");
}
