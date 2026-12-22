/* lower i15: saturating integer intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void sfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) { const SirOperand *a = lv_call_arg(c, 0); t = a ? ty_prune(lv_operand_ty(a)) : NULL; }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static const char *cty(Emit *e, const Type *t) { return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL; }
#define SG(e,c,dst) if (!e || !e->cw || !c || !dst) { sfail(e); return; }

void intrin_int_saturating_add(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s, sc_r%u;", ct,n,a,n,b,n);
    em_printf(e, "if (__builtin_add_overflow(sc_a%u, sc_b%u, &sc_r%u)) {", n,n,n);
    if (sg)
        em_printf(e, "  sc_r%u = (sc_a%u > 0 && sc_b%u > 0) ? (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1) : (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", n,n,n,ct,ct,ct,ct);
    else
        em_printf(e, "  sc_r%u = ~(%s)0;", n,ct);
    em_printf(e, "}");
    em_printf(e, "%s = sc_r%u;", dst,n);
    em_printf(e, "}");
}

void intrin_int_saturating_sub(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s, sc_r%u;", ct,n,a,n,b,n);
    em_printf(e, "if (__builtin_sub_overflow(sc_a%u, sc_b%u, &sc_r%u)) {", n,n,n);
    if (sg)
        em_printf(e, "  sc_r%u = (sc_a%u > sc_b%u) ? (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1) : (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", n,n,n,ct,ct,ct,ct);
    else
        em_printf(e, "  sc_r%u = 0;", n);
    em_printf(e, "}");
    em_printf(e, "%s = sc_r%u;", dst,n);
    em_printf(e, "}");
}

void intrin_int_saturating_mul(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s, sc_r%u;", ct,n,a,n,b,n);
    em_printf(e, "if (__builtin_mul_overflow(sc_a%u, sc_b%u, &sc_r%u)) {", n,n,n);
    if (sg)
        em_printf(e, "  sc_r%u = ((sc_a%u > 0) == (sc_b%u > 0)) ? (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1) : (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", n,n,n,ct,ct,ct,ct);
    else
        em_printf(e, "  sc_r%u = ~(%s)0;", n,ct);
    em_printf(e, "}");
    em_printf(e, "%s = sc_r%u;", dst,n);
    em_printf(e, "}");
}

void intrin_int_saturating_div(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    unsigned line = 1, col = 1;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    cw_include(e->cw, "craft_trap.h", false);
    em_line_col(e, &line, &col);
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_DIV_ZERO);", n, em_file(e), line, col);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s = (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1);", n,ct,n,ct,ct,dst,ct,ct);
    em_printf(e, "else %s = sc_a%u / sc_b%u;", dst,n,n);
    em_printf(e, "}");
}

void intrin_int_saturating_rem(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    unsigned line = 1, col = 1;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    cw_include(e->cw, "craft_trap.h", false);
    em_line_col(e, &line, &col);
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s, sc_b%u = %s;", ct,n,a,n,b);
    em_printf(e, "if (sc_b%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_REM_ZERO);", n, em_file(e), line, col);
    if (sg)
        em_printf(e, "else if (sc_b%u == (%s)-1 && sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s = 0;", n,ct,n,ct,ct,dst);
    em_printf(e, "else %s = sc_a%u %% sc_b%u;", dst,n,n);
    em_printf(e, "}");
}

void intrin_int_saturating_neg(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a; uint32_t n; bool sg;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 1) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s;", ct,n,a);
    if (sg)
        em_printf(e, "if (sc_a%u == (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)))) %s = (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1);", n,ct,ct,dst,ct,ct);
    else
        em_printf(e, "%s = 0;", dst);
    em_printf(e, "else %s = -sc_a%u;", dst,n);
    em_printf(e, "}");
}

void intrin_int_saturating_shl(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n; bool sg;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    sg = ty_is_signed(t);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s; unsigned sc_n%u = (unsigned)%s;", ct,n,a,n,b);
    /* n >= bits */
    em_printf(e, "if (sc_n%u >= (unsigned)(sizeof(%s)*8)) {", n,ct);
    if (sg)
        em_printf(e, "  if (sc_a%u == 0) %s = 0; else if (sc_a%u < 0) %s = (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1))); else %s = (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1);", n,dst,n,dst,ct,ct,dst,ct,ct);
    else
        em_printf(e, "  if (sc_a%u == 0) %s = 0; else %s = ~(%s)0;", n,dst,dst,ct);
    em_printf(e, "} else {");
    if (sg) {
        em_printf(e, "  if (sc_n%u == 0) %s = sc_a%u;", n,dst,n);
        em_printf(e, "  else { unsigned sc_sh%u = (unsigned)(sizeof(%s)*8) - sc_n%u;", n,ct,n);
        em_printf(e, "    unsigned long long sc_ua%u = (unsigned long long)sc_a%u;", n,n);
        em_printf(e, "    unsigned long long sc_hi%u = (sc_a%u >= 0) ? (sc_ua%u >> sc_sh%u) : ((~sc_ua%u) >> sc_sh%u);", n,n,n,n,n,n);
        em_printf(e, "    if (sc_a%u >= 0 && (sc_hi%u != 0 || ((sc_ua%u << sc_n%u) & (1ULL << (sizeof(%s)*8-1))) != 0)) %s = (%s)(((unsigned long long)1 << (sizeof(%s)*8-1)) - 1);", n,n,n,n,ct,dst,ct,ct);
        em_printf(e, "    else if (sc_a%u < 0 && (sc_hi%u != 0 || ((sc_ua%u << sc_n%u) & (1ULL << (sizeof(%s)*8-1))) == 0)) %s = (%s)(-((unsigned long long)1 << (sizeof(%s)*8-1)));", n,n,n,n,ct,dst,ct,ct);
        em_printf(e, "    else %s = (%s)(sc_ua%u << sc_n%u); }", dst,ct,n,n);
    } else {
        em_printf(e, "  if (sc_n%u == 0) %s = sc_a%u;", n,dst,n);
        em_printf(e, "  else if (((unsigned long long)sc_a%u >> ((unsigned)(sizeof(%s)*8) - sc_n%u)) != 0) %s = ~(%s)0;", n,ct,n,dst,ct);
        em_printf(e, "  else %s = (%s)((unsigned long long)sc_a%u << sc_n%u);", dst,ct,n,n);
    }
    em_printf(e, "}");
    em_printf(e, "}");
}

void intrin_int_saturating_shr(Emit *e, const SirCall *c, const char *dst) {
    const Type *t; const char *ct; const char *a,*b; uint32_t n;
    SG(e,c,dst);
    t = int_ty(e,c); ct = cty(e,t);
    if (!ct || lv_call_nargs(c) < 2) { sfail(e); return; }
    a = emit_operand_text(e, lv_call_arg(c,0));
    b = emit_operand_text(e, lv_call_arg(c,1));
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_a%u = %s; unsigned sc_n%u = (unsigned)%s;", ct,n,a,n,b);
    em_printf(e, "if (sc_n%u >= (unsigned)(sizeof(%s)*8)) %s = (sc_a%u < 0) ? (%s)-1 : 0;", n,ct,dst,n,ct);
    if (ty_is_signed(t))
        em_printf(e, "else %s = (sc_n%u == 0) ? sc_a%u : (sc_a%u >= 0 ? (%s)((unsigned long long)sc_a%u >> sc_n%u) : (%s)~((~((unsigned long long)sc_a%u)) >> sc_n%u));", dst,n,n,n,ct,n,n,ct,n,n);
    else
        em_printf(e, "else %s = (%s)((unsigned long long)sc_a%u >> sc_n%u);", dst,ct,n,n);
    em_printf(e, "}");
}
