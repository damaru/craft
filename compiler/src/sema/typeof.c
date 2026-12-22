#include "sema/tc.h"

#include "base/codes.h"

/* M3b B43: `typeof(e)` (Requirement 50 / Q199).
 *
 * The operand is checked in no-effect mode, so no use mode, move, loan or
 * temporary is recorded (`typeof(^x)` creates no loan). The result is exact --
 * ownership and access are kept -- except that its regions are the elided
 * region: the type's `shape` is exactly that type, and is itself when no
 * region occurs.
 *
 * Diagnostics:
 *   E323  the operand names a type
 *   E324  the result carries a region and `cx` is a `pub` signature or a field
 *   E325  the operand needs its own type (a parameter whose type is still being
 *         resolved); cycles through items are M2's demand (E325/E606) */

static bool type_def_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM:
        return true;
    default:
        return false;
    }
}

static bool hty_carries_typeof(const HirTy *ht) {
    uint32_t i;

    if (!ht)
        return false;
    if (ht->kind == HT_TYPEOF)
        return true;
    if (hty_carries_typeof(ht->inner) || hty_carries_typeof(ht->inner2))
        return true;
    for (i = 0; i < ht->args.n; i++)
        if (hty_carries_typeof(ht->args.v[i]))
            return true;
    return false;
}

const Type *tc_resolve_typeof(Tc *tc, HirTy *ht, TypeofCx cx) {
    HirExpr *e;
    const Type *t, *res;
    bool ne0;

    if (!tc || !ht)
        return NULL;
    if (ht->ty)
        return ht->ty;
    e = ht->expr;
    if (!e) {
        ht->ty = ty_err(tc->tctx);
        return tc_err(tc, ht->pos, E_399, "typeof without an operand");
    }

    /* A type where a value is expected is E323, not the general E308. */
    if (e->kind == HX_TYPE || (e->kind == HX_DEF && e->def && type_def_kind(e->def->kind))) {
        /* The operand is a value slot that was filled with a type name; mark it
           so the verifier does not abort on an untyped reachable node. */
        e->ty = ty_err(tc->tctx);
        ht->ty = ty_err(tc->tctx);
        return tc_err(tc, ht->pos, E_323, "typeof of a type");
    }
    /* A parameter (or local) whose own type is not known yet: asking for it
       here would need the answer we are computing. */
    if ((e->kind == HX_LOCAL || e->kind == HX_DEF) && e->def &&
        (e->def->kind == DK_PARAM || e->def->kind == DK_LOCAL) && !e->def->ty) {
        if (e->def->kind == DK_PARAM && e->def->as.local.ty &&
            !hty_carries_typeof(e->def->as.local.ty)) {
            const Type *pt = ty_elab(tc, e->def->as.local.ty, TYOF_LOCAL);

            if (pt && pt->kind != TY_ERR && !(pt->flags & TF_HAS_ERR)) {
                e->ty = pt;
                t = pt;
                goto typed;
            }
        }
        e->ty = ty_err(tc->tctx);
        ht->ty = ty_err(tc->tctx);
        return tc_err(tc, ht->pos, E_325,
                      "typeof needs the type of '%s', which is not known yet",
                      tyctx_sym_str(tc->tctx, e->def->name));
    }

    ne0 = tc->no_effect;
    tc->no_effect = true;
    t = check_expr(tc, e, NULL);
    tc->no_effect = ne0;
    if (!t) {
        ht->ty = ty_err(tc->tctx);
        return tc_err(tc, ht->pos, E_399, "typeof operand has no type");
    }
typed:
    t = ty_prune(t);
    if (t->kind == TY_ERR || (t->flags & TF_HAS_ERR)) {
        ht->ty = t;
        return t;
    }

    /* A public signature or a field must not expose a region. */
    if (cx != TYOF_LOCAL && (t->flags & TF_HAS_REGION)) {
        char buf[256];

        ty_str_buf(tc->tctx, t, buf, sizeof buf);
        ht->ty = ty_err(tc->tctx);
        return tc_err(tc, ht->pos, E_324,
                      "typeof '%s' has a lifetime and cannot be used here", buf);
    }

    /* Regions elided; `shape` is the same type with every region elided and is
       the type itself when none occurs (Requirement 50). */
    res = t->shape ? t->shape : t;
    if (!res)
        res = t;
    ht->ty = res;
    return res;
}
