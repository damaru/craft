/* lower i14: checked integer intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void cfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) {
        const SirOperand *a = lv_call_arg(c, 0);
        t = a ? ty_prune(lv_operand_ty(a)) : NULL;
    }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static bool is_signed_ty(const Type *t) { return t ? ty_is_signed(t) : false; }
static const char *cty(Emit *e, const Type *t) {
    return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL;
}
#define GUARD(e,c,dst) if (!e || !e->cw || !c || !dst) { cfail(e); return; }

void intrin_int_checked_add(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "%s sc_r%u;", ct,n);
    em_printf(e, "if (__builtin_add_overflow(sc_a%u, sc_b%u, &sc_r%u)) %s.tag = (uint8_t)0;", n,n,n,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_r%u; }", dst,dst,n);
    em_printf(e, "}");
}

void intrin_int_checked_sub(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "%s sc_r%u;", ct,n);
    em_printf(e, "if (__builtin_sub_overflow(sc_a%u, sc_b%u, &sc_r%u)) %s.tag = (uint8_t)0;", n,n,n,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_r%u; }", dst,dst,n);
    em_printf(e, "}");
}

void intrin_int_checked_mul(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "%s sc_r%u;", ct,n);
    em_printf(e, "if (__builtin_mul_overflow(sc_a%u, sc_b%u, &sc_r%u)) %s.tag = (uint8_t)0;", n,n,n,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_r%u; }", dst,dst,n);
    em_printf(e, "}");
}

void intrin_int_checked_div(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = is_signed_ty(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) %s.tag = (uint8_t)0;", n,dst);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s.tag = (uint8_t)0;", n,ct,n,ct,ct,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_a%u / sc_b%u; }", dst,dst,n,n);
    em_printf(e, "}");
}

void intrin_int_checked_rem(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = is_signed_ty(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) %s.tag = (uint8_t)0;", n,dst);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s.tag = (uint8_t)0;", n,ct,n,ct,ct,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_a%u %% sc_b%u; }", dst,dst,n,n);
    em_printf(e, "}");
}

void intrin_int_checked_neg(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a; uint32_t n; bool sg;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 1) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    sg = is_signed_ty(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s;", ct,n,a);
    if (sg)
        em_printf(e, "if (sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s.tag = (uint8_t)0;", n,ct,ct,dst);
    else
        em_printf(e, "if (sc_a%u != 0) %s.tag = (uint8_t)0;", n,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (sc_a%u == 0) ? ( %s)0 : -sc_a%u; }", dst,dst,n,ct,n);
    em_printf(e, "}");
}

void intrin_int_checked_shl(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a; const char *nsh; uint32_t n; bool sg;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    nsh = emit_operand_text(e, lv_call_arg(c,1));
    sg = is_signed_ty(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "unsigned sc_n%u = (unsigned)%s;", n, nsh);
    em_printf(e, "unsigned long long sc_u%u = (unsigned long long)%s;", n, a);
    em_printf(e, "if (sc_n%u >= (unsigned)(sizeof(%s)*8)) %s.tag = (uint8_t)0;", n, ct, dst);
    if (sg) {
        em_printf(e, "else {");
        em_printf(e, "  unsigned long long sc_high%u = (sc_n%u == 0) ? 0ULL : (sc_u%u >> ((sizeof(%s)*8) - sc_n%u));", n,n,n,ct,n);
        em_printf(e, "  unsigned long long sc_mask%u = (sc_n%u == 0) ? 0ULL : ((1ULL << sc_n%u) - 1);", n,n,n);
        em_printf(e, "  if (sc_n%u != 0 && sc_high%u != 0ULL && sc_high%u != sc_mask%u) %s.tag = (uint8_t)0;", n,n,n,dst);
        em_printf(e, "  else { %s.tag = (uint8_t)1; %s.payload.Some = (%s)(sc_u%u << sc_n%u); }", dst,dst,ct,n,n);
        em_printf(e, "}");
    } else {
        em_printf(e, "else if (sc_n%u != 0 && (sc_u%u >> ((sizeof(%s)*8) - sc_n%u)) != 0) %s.tag = (uint8_t)0;", n,n,ct,n,dst);
        em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (%s)(sc_u%u << sc_n%u); }", dst,dst,ct,n,n);
    }
    em_printf(e, "}");
}

void intrin_int_checked_shr(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a; const char *nsh; uint32_t n;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    nsh = emit_operand_text(e, lv_call_arg(c,1));
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s; unsigned sc_n%u = (unsigned)%s;", ct, n, a, n, nsh);
    em_printf(e, "if (sc_n%u >= (unsigned)(sizeof(%s)*8)) %s.tag = (uint8_t)0;", n, ct, dst);
    if (ty_is_signed(t))
        em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (sc_n%u == 0) ? sc_a%u : (sc_a%u >= 0 ? (%s)((unsigned long long)sc_a%u >> sc_n%u) : (%s)~((~((unsigned long long)sc_a%u)) >> sc_n%u)); }", dst,dst,n,n,n,ct,n,n,ct,n,n);
    else
        em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (%s)((unsigned long long)sc_a%u >> sc_n%u); }", dst,dst,ct,n,n);
    em_printf(e, "}");
}

void intrin_int_checked_abs(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a; uint32_t n; bool sg;
    GUARD(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 1) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    sg = is_signed_ty(t);
    n = e->ntmp++;
    if (!sg) {
        em_printf(e, "{ %s.tag = (uint8_t)1; %s.payload.Some = %s; }", dst, dst, a);
        return;
    }
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s;", ct,n,a);
    em_printf(e, "if (sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s.tag = (uint8_t)0;", n,ct,ct,dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (sc_a%u < 0) ? -sc_a%u : sc_a%u; }", dst,dst,n,n,n);
    em_printf(e, "}");
}
