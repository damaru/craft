#include <stdlib.h>

#include "sema/pat_int.h"

#include "base/codes.h"
#include "syntax/ast.h"

/* M3c C08: destructuring const/var.  Reached from check_let when the declared
   binder is not a simple name.  The initializer is typed like the simple path
   (annotation drives an expected type, otherwise it infers), then pat_check
   checks the pattern against that type and collects its binders.  A refutable
   pattern has no else form here, so it is E300; every binder is still bound so
   later statements do not cascade into unknown-name errors. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool is_void(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static bool mutable_stmt(const HirStmt *st) {
    return st->ast && st->ast->kind == NK_LET && st->ast->aux == LET_VAR;
}

/* Types the initializer or, without one, the annotated binder type.  Mirrors
   check_let's simple-binder path so the initializer's use mode and coerced
   type are recorded the same way. */
static const Type *init_ty(Tc *tc, HirStmt *st) {
    const Type *t;

    if (st->ty) {
        t = ty_elab(tc, st->ty, TYOF_LOCAL);
        if (is_void(t))
            t = tc_err(tc, st->pos, E_319,
                       "a binding cannot have type 'void'");
        if (st->init) {
            Expect want;

            want.ty = t;
            want.cx = CX_VALUE;
            (void)check_expr(tc, st->init, has_err(t) ? NULL : &want);
            if (!has_err(t) && !has_err(st->init->ty))
                (void)tc_coerce(tc, st->init, t);
        } else if (!has_err(t)) {
            (void)tc_require_zeroable(tc, t, st->pos,
                                      "a binding without an initializer");
        }
        return t;
    }

    if (st->init) {
        t = check_expr(tc, st->init, NULL);
        if (is_void(t))
            t = tc_err(tc, st->pos, E_319,
                       "a binding cannot have type 'void'");
        return t;
    }

    return tc_err(tc, st->pos, E_311,
                  "cannot infer the type of the binding; add a type annotation");
}

const Type *check_let_pat(Tc *tc, HirStmt *st, const Expect *ex) {
    const Type *t;
    const Type *scrut;
    PatBinds binds = { 0 };
    PatCx cx;
    bool mut;
    uint32_t i;

    (void)ex;
    if (!tc || !st)
        return NULL;

    t = init_ty(tc, st);
    /* A coerced initializer already carries the annotated type; an errored
       binding type suppresses further per-field pattern diagnostics. */
    scrut = has_err(t) ? t : (st->init && st->init->ty ? st->init->ty : t);

    if (!st->pat)
        return void_ty(tc);

    cx.tc = tc;
    cx.scrut = scrut;
    /* BM_VALUE: pat_check peels one leading borrow itself (`const (a, b) =
       &t;` binds `a`/`b` as `ref`), which a pre-set mode made unreachable. */
    cx.mode = BM_VALUE;
    cx.refutable = false;
    cx.binds = &binds;
    (void)pat_check(&cx, st->pat);

    if (cx.refutable)
        (void)tc_err(tc, st->pat->pos, E_300,
                     "this pattern can fail to match; use 'match' instead");

    mut = mutable_stmt(st);
    for (i = 0; i < binds.v.n; i++) {
        HirDef *d = binds.v.v[i].var;

        if (!d)
            continue;
        d->as.local.ty = st->ty;
        if (mut)
            d->flags |= DF_MUTABLE;
        else
            d->flags &= ~(uint32_t)DF_MUTABLE;
        tc_scope_bind(tc, d);
    }
    free(binds.v.v);          /* caller-owned binder list */

    return void_ty(tc);
}
