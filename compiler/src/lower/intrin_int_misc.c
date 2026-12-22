/* lower i18: misc integer intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void mfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) { const SirOperand *a = lv_call_arg(c, 0); t = a ? ty_prune(lv_operand_ty(a)) : NULL; }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static const char *cty(Emit *e, const Type *t) { return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL; }
#define MG(e,c,dst) if (!e || !e->cw || !c || !dst) { mfail(e); return; }

void intrin_int_pow(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n; unsigned line=1,col=1;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){mfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){mfail(e);return;}
    n=e->ntmp++;
    cw_include(e->cw,"craft_trap.h",false);
    em_line_col(e,&line,&col);
    em_printf(e, "{ %s sc_r%u = 1, sc_b%u = %s; unsigned sc_e%u = (unsigned)%s, sc_i%u; int sc_ok%u = 1;", ct,n,n,a,n,b,n,n);
    em_printf(e, "  for (sc_i%u = 0; sc_i%u < sc_e%u; sc_i%u++) {", n,n,n,n);
    em_printf(e, "    %s sc_nr%u;", ct,n);
    em_printf(e, "    if (__builtin_mul_overflow(sc_r%u, sc_b%u, &sc_nr%u)) { sc_ok%u = 0; break; }", n,n,n,n);
    em_printf(e, "    sc_r%u = sc_nr%u;", n,n);
    em_printf(e, "  }");
    em_printf(e, "  if (!sc_ok%u) sc_trap(%s, %uu, %uu, SC_TRAP_OVERFLOW);", n, em_file(e), line, col);
    em_printf(e, "  else %s = sc_r%u; }", dst,n);
}

void intrin_int_checked_pow(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){mfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){mfail(e);return;}
    n=e->ntmp++;
    em_printf(e, "{ %s sc_r%u = 1, sc_b%u = %s; unsigned sc_e%u = (unsigned)%s, sc_i%u; int sc_ok%u = 1;", ct,n,n,a,n,b,n,n);
    em_printf(e, "  for (sc_i%u = 0; sc_i%u < sc_e%u; sc_i%u++) {", n,n,n,n);
    em_printf(e, "    %s sc_nr%u;", ct,n);
    em_printf(e, "    if (__builtin_mul_overflow(sc_r%u, sc_b%u, &sc_nr%u)) { sc_ok%u = 0; break; }", n,n,n,n);
    em_printf(e, "    sc_r%u = sc_nr%u;", n,n);
    em_printf(e, "  }");
    em_printf(e, "  if (!sc_ok%u) %s.tag = (uint8_t)0;", n,dst);
    em_printf(e, "  else { %s.tag = (uint8_t)1; %s.payload.Some = sc_r%u; } }", dst,dst,n);
}

void intrin_int_isqrt(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a; uint32_t n; unsigned line=1,col=1;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){mfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){mfail(e);return;}
    if (ty_is_signed(t)) {
        cw_include(e->cw,"craft_trap.h",false);
        em_line_col(e,&line,&col);
        em_printf(e, "if (%s < 0) sc_trap(%s, %uu, %uu, SC_TRAP_OVERFLOW);", a, em_file(e), line, col);
    }
    n=e->ntmp++;
    em_printf(e, "{ %s sc_x%u = %s, sc_r%u = 0;", ct,n,a,n);
    em_printf(e, "  while (sc_r%u + 1 <= sc_x%u / (sc_r%u + 1)) sc_r%u++;", n,n,n,n);
    em_printf(e, "  %s = sc_r%u; }", dst,n);
}

void intrin_int_gcd(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){mfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){mfail(e);return;}
    n=e->ntmp++;
    em_printf(e, "{ %s sc_a%u = %s, sc_b%u = %s, sc_t%u;", ct,n,a,n,b,n);
    em_printf(e, "  while (sc_b%u != 0) { sc_t%u = sc_b%u; sc_b%u = sc_a%u %% sc_b%u; sc_a%u = sc_t%u; }", n,n,n,n,n,n,n,n);
    em_printf(e, "  %s = sc_a%u; }", dst,n);
}

void intrin_int_abs_diff(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a,*b;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){mfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){mfail(e);return;}
    /* result is unsigned same width; difference computed in unsigned to avoid UB */
    em_printf(e, "%s = (unsigned long long)(%s > %s ? (unsigned long long)%s - (unsigned long long)%s : (unsigned long long)%s - (unsigned long long)%s);", dst,a,b,a,b,b,a);
}
