#include "sema/tc.h"

#include "base/codes.h"
#include "sema/traits.h"
#include "sema/hir_core.h"

/* M3b B17: `e as T` (language.md §4.8).  cast_class owns the table; this file
   turns its answer into a type, rejects the unlisted rows with E314, records
   the unsafe flag M5 reads, and checks that an enum-to-integer cast can hold
   every discriminant (Q200). */

static const Type *cast_err(Tc *tc, HirExpr *e, const char *fmt,
                            const Type *from, const Type *to) {
    char fs[192], ts[192];

    if (from)
        ty_str_buf(tc->tctx, from, fs, sizeof fs);
    else
        fs[0] = '\0';
    if (to)
        ty_str_buf(tc->tctx, to, ts, sizeof ts);
    else
        ts[0] = '\0';
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_314, fmt, fs, ts);
}

static bool enum_discs_fit(Tc *tc, const Type *enum_ty, PrimKind pk) {
    const HirDef *en = enum_ty->decl;
    const Type *under;
    bool sgn = false;

    if (!en || en->kind != DK_ENUM)
        return true;
    under = en->as.en.underlying ? ty_prune(en->as.en.underlying->ty) : NULL;
    if (under && under->kind == TY_PRIM)
        sgn = prim_is_signed((PrimKind)under->prim);
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        uint64_t bits, mag;
        bool neg;

        if (!enum_disc_of(tc, enum_ty, i, &bits))
            continue;
        neg = sgn && (int64_t)bits < 0;
        mag = neg ? (uint64_t)0 - bits : bits;
        if (!prim_fits(pk, neg, mag))
            return false;
    }
    return true;
}

const Type *check_cast(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *from, *to;
    enum CastClass cls;

    (void)ex;
    if (!e)
        return NULL;
    if (!e->tyarg) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "cast without a target type");
    }

    from = check_expr(tc, e->a, NULL);
    to = ty_elab(tc, e->tyarg, TYOF_LOCAL);
    if (!from || !to) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399,
                      "cast without an operand or target type");
    }

    from = ty_prune(from);
    to = ty_prune(to);
    if (from->kind == TY_ERR || (from->flags & TF_HAS_ERR) ||
        to->kind == TY_ERR || (to->flags & TF_HAS_ERR)) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    cls = cast_class(tc->tctx, from, to);
    if (cls == CAST_NONE)
        return cast_err(tc, e, "cannot cast '%s' to '%s'", from, to);
    if (cls == CAST_ENUM_INT && !enum_discs_fit(tc, from, (PrimKind)to->prim))
        return cast_err(tc, e,
                        "cannot cast '%s' to '%s': the target cannot hold "
                        "every discriminant", from, to);
    if (cls == CAST_UNSAFE)
        e->flags2 |= F2_NEEDS_UNSAFE;

    e->ty = to;
    return to;
}
