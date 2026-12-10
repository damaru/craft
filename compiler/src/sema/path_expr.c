#include "sema/tc.h"

#include "base/codes.h"

/* M3b B30: paths as values.  A local or parameter yields its declared type;
   an item is typed through its own item checker (a constant or global through
   tc_item_const/tc_item_var, a function through its signature); a variant
   name is a unit-variant construction.  A type, module or other non-value
   declaration used as a value is E308. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static const Type *item_value(Tc *tc, HirExpr *e, HirDef *d) {
    if (!d->ty) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "'%s' has no type",
                      tyctx_sym_str(tc->tctx, d->name));
    }
    e->ty = d->ty;
    if (has_err(d->ty))
        return e->ty;
    return e->ty;
}

const Type *check_path(Tc *tc, HirExpr *e, const Expect *ex) {
    HirDef *d;
    const Type *t;

    if (!tc || !e)
        return NULL;
    if (e->kind == HX_TYPE) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_308, "a type is not a value");
    }

    d = e->def;
    if (!d) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "path without a resolved declaration");
    }

    switch (d->kind) {
    case DK_LOCAL:
    case DK_PARAM:
        if (!d->ty) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_399, "'%s' has no type yet",
                          tyctx_sym_str(tc->tctx, d->name));
        }
        e->ty = d->ty;
        return e->ty;
    case DK_CONST:
        (void)tc_item_const(tc, d);
        return item_value(tc, e, d);
    case DK_VAR:
        (void)tc_item_var(tc, d);
        return item_value(tc, e, d);
    case DK_FN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
        t = sig_of(tc, d);
        if (!t) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_399, "function '%s' has no signature",
                          tyctx_sym_str(tc->tctx, d->name));
        }
        e->ty = t;
        return t;
    case DK_VARIANT:
        return check_variant(tc, e, ex);
    case DK_FIELD:
        return check_field(tc, e, ex);
    default:
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_308,
                      "'%s' is a type and cannot be used as a value",
                      tyctx_sym_str(tc->tctx, d->name));
    }
}
