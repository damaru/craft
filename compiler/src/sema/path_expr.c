#include "sema/tc.h"

#include "base/codes.h"

/* paths as values. A local or parameter yields its declared type;
   an item is typed through its own item checker (a constant or global through
   tc_item_const/tc_item_var, a function through its signature); a variant
   name is a unit-variant construction. A type, module or other non-value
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
        if ((d->flags & DF_GHOST) && !tc->in_ghost && !tc->no_effect) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_500,
                          "ghost binding '%s' cannot be used in a runtime expression",
                          tyctx_sym_str(tc->tctx, d->name));
        }
        e->ty = d->ty;
        return e->ty;
    case DK_CONST:
        (void)tc_item_const(tc, d);
        return item_value(tc, e, d);
    case DK_CPARAM:
        /* A `const` parameter names a compile-time value: `ty_elab` reads it
           for an array length (`[n]i32`) or a type argument, and where it is
           written as a value it takes the declared type (#4).
           Q205: an integer const parameter used as a run-time value is an
           untyped integer constant: it takes an integer context type when one
           is expected (so `axis < R`, `x + R` and `return R` keep the context's
           width) and otherwise the index width `usize` that array lengths and
           const arguments already use. `bool` and `char` parameters keep
           their declared type. */
        if (d->as.local.ty) {
            const Type *decl = ty_elab(tc, d->as.local.ty, TYOF_LOCAL);

            if ((d->flags & DF_GHOST) && !tc->in_ghost && !tc->no_effect) {
                e->ty = ty_err(tc->tctx);
                return tc_err(tc, e->pos, E_500,
                              "ghost parameter '%s' cannot be used in a runtime expression",
                              tyctx_sym_str(tc->tctx, d->name));
            }
            if (decl && !has_err(decl)) {
                e->cterm = cterm_param(tc->tctx, d,
                                       ty_param_index(tc, d, DK_CPARAM));
                if (ty_is_int(decl)) {
                    const Type *hint = (ex && ex->ty) ? ty_prune(ex->ty) : NULL;

                    if (hint && ty_is_int(hint))
                        e->ty = hint;
                    else
                        e->ty = ty_prim(tc->tctx, P_USIZE);
                } else {
                    e->ty = decl;
                }
                return e->ty;
            }
        }
        e->ty = ty_err(tc->tctx);
        return e->ty;
    case DK_VAR:
        (void)tc_item_var(tc, d);
        /* §6.4: reading, writing or borrowing a top-level `var` global is an
           `unsafe` operation (§12.3); outside an `unsafe` block it is E401
           (§12.4). This is the one site every route takes: a plain read is
           check_path itself, an assignment target is typed by check_assign
           through check_expr before place_ok runs, and `&G`/`^G` is typed by
           check_borrow through check_expr as well. A `DK_VAR` is an item; a
           mutable local is DK_LOCAL and a `var` parameter is DK_PARAM, so no
           test for the global's storage is needed here. */
        /* `typeof(e)`/`meta.type_of(e)` type their operand without evaluating
           it (tc->no_effect, typeof.c), so naming a global there is not the
           read §12.3 is about: it can neither race nor observe a value. */
        if (!tc->in_unsafe && !tc->no_effect) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_401,
                          "reading, writing or borrowing a `var` global "
                          "requires `unsafe`");
        }
        return item_value(tc, e, d);
    case DK_FN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
        t = sema_sig_of(tc, d);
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
