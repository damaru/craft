/* lower i16: wrapping integer intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void wfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) { const SirOperand *a = lv_call_arg(c, 0); t = a ? ty_prune(lv_operand_ty(a)) : NULL; }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static const char *cty(Emit *e, const Type *t) { return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL; }
#define WG(e,c,dst) if (!e || !e->cw || !c || !dst) { wfail(e); return; }

void intrin_int_wrapping_add(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    em_printf(e, "%s = (%s)((unsigned long long)%s + (unsigned long long)%s);", dst,ct,a,b);
}
void intrin_int_wrapping_sub(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    em_printf(e, "%s = (%s)((unsigned long long)%s - (unsigned long long)%s);", dst,ct,a,b);
}
void intrin_int_wrapping_mul(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    em_printf(e, "%s = (%s)((unsigned long long)%s * (unsigned long long)%s);", dst,ct,a,b);
}
void intrin_int_wrapping_div(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a,*b; uint32_t n; bool sg;
    unsigned line=1,col=1;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    sg=ty_is_signed(t);
    n=e->ntmp++;
    cw_include(e->cw,"craft_trap.h",false);
    em_line_col(e,&line,&col);
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_DIV_ZERO);", n, em_file(e), line, col);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s = (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", n,ct,n,ct,ct,dst,ct,ct);
    else
        em_printf(e, "else %s = sc_a%u / sc_b%u;", dst,n,n);
    if (sg)
        em_printf(e, "else %s = sc_a%u / sc_b%u;", dst,n,n);
    em_printf(e, "}");
}
void intrin_int_wrapping_rem(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a,*b; uint32_t n; bool sg;
    unsigned line=1,col=1;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    sg=ty_is_signed(t);
    n=e->ntmp++;
    cw_include(e->cw,"craft_trap.h",false);
    em_line_col(e,&line,&col);
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_REM_ZERO);", n, em_file(e), line, col);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s = 0;", n,ct,n,ct,ct,dst);
    em_printf(e, "else %s = sc_a%u %% sc_b%u;", dst,n,n);
    em_printf(e, "}");
}
void intrin_int_wrapping_neg(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){wfail(e);return;}
    em_printf(e, "%s = (%s)(-(unsigned long long)%s);", dst,ct,a);
}
void intrin_int_wrapping_shl(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    n=e->ntmp++;
    em_printf(e, "{ unsigned sc_n%u = (unsigned)%s %% (sizeof(%s)*8);", n,b,ct);
    em_printf(e, "  %s = (%s)((unsigned long long)%s << sc_n%u); }", dst,ct,a,n);
}
void intrin_int_wrapping_shr(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a,*b; uint32_t n; bool sg;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){wfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){wfail(e);return;}
    sg=ty_is_signed(t);
    n=e->ntmp++;
    em_printf(e, "{ %s sc_a%u = %s; unsigned sc_n%u = (unsigned)%s %% (sizeof(%s)*8);", ct,n,a,n,b,ct);
    if (sg)
        em_printf(e, "  %s = (sc_n%u == 0) ? sc_a%u : (sc_a%u >= 0 ? (%s)((unsigned long long)sc_a%u >> sc_n%u) : (%s)~((~((unsigned long long)sc_a%u)) >> sc_n%u)); }", dst,n,n,n,ct,n,n,ct,n,n);
    else
        em_printf(e, "  %s = (%s)((unsigned long long)sc_a%u >> sc_n%u); }", dst,ct,n,n);
}
void intrin_int_abs(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a;
    unsigned line=1,col=1;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){wfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){wfail(e);return;}
    cw_include(e->cw,"craft_trap.h",false);
    em_line_col(e,&line,&col);
    em_printf(e, "if (%s == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) sc_trap(%s, %uu, %uu, SC_TRAP_OVERFLOW);", a,ct,ct,em_file(e),line,col);
    em_printf(e, "else %s = (%s)(%s < 0 ? -(long long)%s : (long long)%s);", dst,ct,a,a,a);
}
void intrin_int_wrapping_abs(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){wfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){wfail(e);return;}
    em_printf(e, "%s = (%s)(%s < 0 ? -(unsigned long long)%s : (unsigned long long)%s);", dst,ct,a,a,a);
}
void intrin_int_unsigned_abs(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){wfail(e);return;}
    t=int_ty(e,c); ct=cty(e,t); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){wfail(e);return;}
    em_printf(e, "%s = (%s)((%s) < 0 ? -(unsigned long long)(%s) : (unsigned long long)(%s));", dst,"unsigned long long",a,a,a);
}
