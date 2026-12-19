/* M6c2 i19: conversion intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void cfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) { const SirOperand *a = lv_call_arg(c, 0); t = a ? ty_prune(lv_operand_ty(a)) : NULL; }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static const char *cty(Emit *e, const Type *t) { return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL; }
#define CG(e,c,dst) if (!e || !e->cw || !c || !dst) { cfail(e); return; }

void intrin_conv_checked_from(Emit *e, const SirCall *c, const char *dst) {
    const Type *T, *I; const char *ct, *ci; const char *a; uint32_t n; bool sgT, sgI;
    CG(e,c,dst);
    T = int_ty(e,c); ct = cty(e,T);
    I = NULL;
    if (lv_call_ntargs(c) > 1) I = lv_call_targ(c, 1);
    if (!I && lv_call_nargs(c) > 0) { const SirOperand *o = lv_call_arg(c,0); I = o ? ty_prune(lv_operand_ty(o)) : NULL; }
    ci = cty(e,I);
    if (!ct || !ci || lv_call_nargs(c) < 1) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    if (!a) { cfail(e); return; }
    sgT = ty_is_signed(T); sgI = I ? ty_is_signed(I) : false;
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_x%u = %s;", ci,n,a);
    if (sgI) {
        if (sgT)
            em_printf(e, "if ((long long)sc_x%u < (long long)(%s)(-((unsigned long long)1 << (sizeof(%s)*8-1))) || (long long)sc_x%u > (long long)(%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1)) %s.tag = (uint8_t)0;",
                      n,ct,ct,n,ct,ct,dst);
        else
            em_printf(e, "if ((long long)sc_x%u < 0 || (unsigned long long)sc_x%u > (unsigned long long)~(%s)0) %s.tag = (uint8_t)0;",
                      n,n,ct,dst);
    } else {
        if (sgT)
            em_printf(e, "if ((unsigned long long)sc_x%u > (unsigned long long)(%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1)) %s.tag = (uint8_t)0;",
                      n,ct,ct,dst);
        else
            em_printf(e, "if ((unsigned long long)sc_x%u > (unsigned long long)~(%s)0) %s.tag = (uint8_t)0;",
                      n,ct,dst);
    }
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = (%s)sc_x%u; }", dst,dst,ct,n);
    em_printf(e, "}");
}

void intrin_conv_min_value(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct;
    CG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct) { cfail(e); return; }
    if (ty_is_signed(t))
        em_printf(e, "%s = (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", dst,ct,ct);
    else
        em_printf(e, "%s = (%s)0;", dst,ct);
}

void intrin_conv_max_value(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct;
    CG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct) { cfail(e); return; }
    if (ty_is_signed(t))
        em_printf(e, "%s = (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1);", dst,ct,ct);
    else
        em_printf(e, "%s = ~(%s)0;", dst,ct);
}

void intrin_conv_from_int(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a;
    CG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 1) { cfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    if (!a) { cfail(e); return; }
    /* Plain enum from_int lowering lives in emit_variant.c; this covers the
       integer conversion spelling only. */
    em_printf(e, "%s = (%s)%s;", dst,ct,a);
}
