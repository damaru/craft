#include "meta_typeof.h"

#include "ct_int.h"
#include "sema/infer.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/tc.h"

/* spec/lib/meta.md §5.9 (Q199): the checked type of a value expression,
 * without evaluating it.
 *
 * The work is `typeof`'s, done on a *standalone* HirExpr: the argument's
 * syntax is built in the scope it was written in, checked with
 * `tc->no_effect` set (so no use mode, move, loan or temporary exists to
 * record), and the resulting Type is region-elided with the type layer's own
 * `shape` field -- the field `typeof` and `type_name` use, not a second
 * elision table.
 *
 * Diagnostics:
 *   E308  the argument is not syntax at all (an internal boundary failure)
 *   E609  the checked type mentions an abstract item parameter
 *   (the typer's own diagnostic for an argument that does not check, at the
 *   argument's real position -- type_of adds nothing) */

/* A Type as the CV_TYPE value std/meta returns: an HT_NAME HirTy already
 * carrying the resolved Type, the shape hty_ty gives in meta_types.c. */
static HirTy *type_value(Sema *s, Pos at, const Type *ty) {
    HirTy *ht = hty_new(s, HT_NAME, at);

    ht->ty = ty;
    return ht;
}

/* The scope the argument's syntax is checked in.  Caller-written syntax (the
 * usual case: a macro receives `e: expr`) resolves in the caller's scope, the
 * one the expansion builds in; a token produced by a quote carries its own
 * definition-site scope (Q152) and that wins.  `s->ct_defsite` is the floor
 * for a call made while an expansion result is being built. */
static HirScope *arg_scope(Sema *s, CtCtx *cx, const CtVal *v) {
    if (v && v->k == CV_TOKEN && v->as.tok.scope)
        return v->as.tok.scope;
    if (cx->scope)
        return cx->scope;
    return s->ct_defsite;
}

static int bi_type_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs > 0 ? call->args[0] : NULL;
    const Node *node;
    HirExpr *he;
    Tc *tc = tc_for_sema(cx->sema);
    Infer *in0;
    TcScope *sc0;
    HirDef *f0;
    HirUnit *u0;
    const Expect *ex0;
    bool ne0;
    const Type *t;
    HirScope *scope;
    Pos at;

    if (!v || v->k != CV_TOKEN || !v->as.tok.node) {
        ct_trap(cx, 308, call->pos, "type_of() needs an expression argument");
        return 1;
    }
    if (!tc || !tc->tctx) {
        ct_trap(cx, 606, call->pos, "type_of: the type checker is not available");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    node = v->as.tok.node;
    at = node_pos(node);
    scope = arg_scope(cx->sema, cx, v);

    /* Build the expression, then check it.  `hir_expr` resolves every name in
       SCOPE and reports what it cannot resolve itself; nothing is evaluated,
       so a call in the argument is typed and not run. */
    he = ct_hir_expr_unexpanded(cx->sema, scope, cx->seq, node);
    if (!he || he->kind == HX_ERR)
        return 1;

    in0 = tc->infer;
    sc0 = tc->scope;
    f0 = tc->fn;
    u0 = tc->unit;
    ex0 = tc->expect;
    ne0 = tc->no_effect;
    tc->infer = infer_new(tc->tctx, tc->diags);
    tc->unit = cx->unit ? cx->unit : tc->unit;
    tc->fn = cx->fn;
    tc->no_effect = true;              /* no loan, move, temp or use mode */
    tc_scope_push(tc);

    t = check_expr(tc, he, NULL);
    infer_solve(tc->infer);
    infer_finish(tc->infer);
    t = ty_prune(t);

    infer_free(tc->infer);
    while (tc->scope != sc0)
        tc_scope_pop(tc);
    tc->infer = in0;
    tc->scope = sc0;
    tc->fn = f0;
    tc->unit = u0;
    tc->expect = ex0;
    tc->no_effect = ne0;

    if (!t) {
        /* check_expr reported already; do not add a second diagnostic. */
        he->ty = ty_err(tc->tctx);
        return 1;
    }
    if (t->kind == TY_ERR || (t->flags & TF_HAS_ERR))
        return 1;
    if (t->flags & TF_HAS_PARAM) {
        char buf[192];

        ty_str_buf(tc->tctx, t, buf, sizeof buf);
        ct_trap(cx, 609, at,
                "type_of: the type '%s' depends on an abstract type parameter", buf);
        return 1;
    }

    /* Regions elided: exactly the type `typeof` prints and `type_name`
       spells.  `shape` is the type itself when no region occurs. */
    t = t->shape ? t->shape : t;

    out->k = CV_TYPE;
    out->as.ty = type_value(cx->sema, at, t);
    return 0;
}

void ct_register_meta_typeof(void) {
    (void)ct_register_intrinsic("std/meta", "type_of", bi_type_of);
}
