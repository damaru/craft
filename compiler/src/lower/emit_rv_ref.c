/* M6c1 c23: RV_REF (borrow and address).
 *
 * A borrow of an owned box (`own(T)` / `gc(T)`) is a deref-borrow: the
 * owner's C value is already the pointer `T *`, so the borrow is that value.
 * Every other borrow is the address of the place; a reborrow of a `mut(T)`
 * place is `&(*p)`, which C folds to `p`.  A write through a `ref` to an
 * interior-mutable type casts the const away in emit_place.c (Q155), so the
 * borrow itself is the plain address.  Two-phase and active exclusive
 * borrows have the same C representation. */

#include "lower/emit_int.h"

static bool owner_type(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_OWN || t->kind == TY_GC)
        return true;
    if (t->kind == TY_DYN && (uint8_t)(t->aux & 3u) == (uint8_t)DYN_OWN)
        return true;
    return false;
}

bool emit_rv_ref(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirPlace *p;
    const Type *rt, *pt;
    const char *ct, *expr, *body;

    if (!e || !dst || !rv)
        return false;
    p = lv_rvalue_place(rv);
    rt = em_ty(e, lv_rvalue_ty(rv));
    pt = emit_place_type(e, p);
    ct = rt ? em_type_name(e, rt) : NULL;
    body = emit_place_text(e, p);
    if (rt && pt && ty_prune(rt)->kind == TY_DYN &&
        ty_prune(pt)->kind == TY_DYN) {
        const Type *dt = ty_prune(rt);
        const char *data;

        if ((dt->aux & 3u) == (uint8_t)DYN_REF)
            data = em_fmt(e, "(const void *)((%s).data)", body);
        else
            data = em_fmt(e, "(void *)((%s).data)", body);
        expr = em_fmt(e, "(%s){ %s, (%s).vt }", ct ? ct : "void *", data, body);
        em_printf(e, "%s = %s;", emit_place_text(e, dst), expr);
        return true;
    }
    if (rt && pt) {
        const Type *rk = ty_prune(rt), *pk = ty_prune(pt);
        if ((rk->kind == TY_SLICE || rk->kind == TY_SLICE_MUT || rk->kind == TY_STR) &&
            (pk->kind == TY_SLICE || pk->kind == TY_SLICE_MUT || pk->kind == TY_STR)) {
            em_printf(e, "%s = %s;", emit_place_text(e, dst), body);
            return true;
        }
    }
    if (owner_type(pt) && em_is_ptr(rt))
        expr = em_fmt(e, "((%s)(%s))", ct ? ct : "void *", body);
    else
        expr = em_fmt(e, "((%s)(&(%s)))", ct ? ct : "void *", body);
    em_printf(e, "%s = %s;", emit_place_text(e, dst), expr);
    return true;
}
