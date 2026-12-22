/* lower i17: bit integer intrinsic emitters. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

static void bfail(Emit *e) { if (e) e->failed = true; }
static const Type *int_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;
    if (lv_call_ntargs(c) > 0) t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) { const SirOperand *a = lv_call_arg(c, 0); t = a ? ty_prune(lv_operand_ty(a)) : NULL; }
    if (!t) t = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    return t;
}
static const char *cty(Emit *e, const Type *t) { return (e && e->cw && t) ? ctype_of(e->cw, t) : NULL; }
#define BG(e,c,dst) if (!e || !e->cw || !c || !dst) { bfail(e); return; }

void intrin_int_count_ones(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    em_printf(e, "{ unsigned long long sc_m%u = (sizeof(%s)*8 == 64) ? ~0ULL : ((1ULL << (sizeof(%s)*8)) - 1);", e->ntmp, ct, ct);
    em_printf(e, "  unsigned long long sc_v%u = ((unsigned long long)%s) & sc_m%u;", e->ntmp, a, e->ntmp);
    em_printf(e, "  %s = (uint32_t)__builtin_popcountll(sc_v%u); }", dst, e->ntmp);
    e->ntmp++;
}

void intrin_int_leading_zeros(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    em_printf(e, "{ unsigned long long sc_m%u = (sizeof(%s)*8 == 64) ? ~0ULL : ((1ULL << (sizeof(%s)*8)) - 1);", e->ntmp, ct, ct);
    em_printf(e, "  unsigned long long sc_v%u = ((unsigned long long)%s) & sc_m%u;", e->ntmp, a, e->ntmp);
    em_printf(e, "  if (sc_v%u == 0) %s = (uint32_t)(sizeof(%s)*8);", e->ntmp, dst, ct);
    em_printf(e, "  else %s = (uint32_t)(__builtin_clzll(sc_v%u) - (64 - (sizeof(%s)*8))); }", dst, e->ntmp, ct);
    e->ntmp++;
}

void intrin_int_trailing_zeros(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    em_printf(e, "{ unsigned long long sc_m%u = (sizeof(%s)*8 == 64) ? ~0ULL : ((1ULL << (sizeof(%s)*8)) - 1);", e->ntmp, ct, ct);
    em_printf(e, "  unsigned long long sc_v%u = ((unsigned long long)%s) & sc_m%u;", e->ntmp, a, e->ntmp);
    em_printf(e, "  if (sc_v%u == 0) %s = (uint32_t)(sizeof(%s)*8);", e->ntmp, dst, ct);
    em_printf(e, "  else %s = (uint32_t)__builtin_ctzll(sc_v%u); }", dst, e->ntmp);
    e->ntmp++;
}

void intrin_int_rotate_left(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){bfail(e);return;}
    n=e->ntmp++;
    em_printf(e, "{ unsigned long long sc_m%u = (sizeof(%s)*8 == 64) ? ~0ULL : ((1ULL << (sizeof(%s)*8)) - 1);", n, ct, ct);
    em_printf(e, "  unsigned long long sc_v%u = ((unsigned long long)%s) & sc_m%u;", n, a, n);
    em_printf(e, "  unsigned sc_n%u = (unsigned)%s %% (sizeof(%s)*8);", n, b, ct);
    em_printf(e, "  if (sc_n%u == 0) %s = (%s)sc_v%u;", n, dst, ct, n);
    em_printf(e, "  else %s = (%s)(((sc_v%u << sc_n%u) | (sc_v%u >> ((sizeof(%s)*8) - sc_n%u))) & sc_m%u); }", dst, ct, n, n, n, ct, n, n);
}

void intrin_int_rotate_right(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a,*b; uint32_t n;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<2){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0)); b=emit_operand_text(e,lv_call_arg(c,1));
    if(!ct||!a||!b){bfail(e);return;}
    n=e->ntmp++;
    em_printf(e, "{ unsigned long long sc_m%u = (sizeof(%s)*8 == 64) ? ~0ULL : ((1ULL << (sizeof(%s)*8)) - 1);", n, ct, ct);
    em_printf(e, "  unsigned long long sc_v%u = ((unsigned long long)%s) & sc_m%u;", n, a, n);
    em_printf(e, "  unsigned sc_n%u = (unsigned)%s %% (sizeof(%s)*8);", n, b, ct);
    em_printf(e, "  if (sc_n%u == 0) %s = (%s)sc_v%u;", n, dst, ct, n);
    em_printf(e, "  else %s = (%s)(((sc_v%u >> sc_n%u) | (sc_v%u << ((sizeof(%s)*8) - sc_n%u))) & sc_m%u); }", dst, ct, n, n, n, ct, n, n);
}

void intrin_int_swap_bytes(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    em_printf(e, "switch (sizeof(%s)) {", ct);
    em_printf(e, "  case 1: %s = %s; break;", dst,a);
    em_printf(e, "  case 2: %s = (%s)__builtin_bswap16((uint16_t)%s); break;", dst,ct,a);
    em_printf(e, "  case 4: %s = (%s)__builtin_bswap32((uint32_t)%s); break;", dst,ct,a);
    em_printf(e, "  case 8: %s = (%s)__builtin_bswap64((uint64_t)%s); break;", dst,ct,a);
    em_printf(e, "  default: %s = %s; break;", dst,a);
    em_printf(e, "}");
}

void intrin_int_to_le(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    if (e->cfg && e->cfg->endian != 0) { /* big-endian target: swap */
        intrin_int_swap_bytes(e, c, dst);
    } else {
        em_printf(e, "%s = %s;", dst,a);
    }
}

void intrin_int_to_be(Emit *e, const SirCall *c, const char *dst) {
    const char *ct,*a;
    if (!e||!e->cw||!c||!dst||lv_call_nargs(c)<1){bfail(e);return;}
    ct=cty(e,int_ty(e,c)); a=emit_operand_text(e,lv_call_arg(c,0));
    if(!ct||!a){bfail(e);return;}
    if (e->cfg && e->cfg->endian != 0) { /* big-endian: identity */
        em_printf(e, "%s = %s;", dst,a);
    } else {
        intrin_int_swap_bytes(e, c, dst);
    }
}

void intrin_int_from_le(Emit *e, const SirCall *c, const char *dst) {
    intrin_int_to_le(e,c,dst);
}

void intrin_int_from_be(Emit *e, const SirCall *c, const char *dst) {
    intrin_int_to_be(e,c,dst);
}
