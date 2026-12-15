#include "meta_assert.h"

#include "ct_int.h"
#include "meta_pos.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "token_int.h"

/* Nothing in an item or statement position: an empty token.  The expansion
 * driver recognises it (node == NULL, no tokens) and produces no HIR. */
static void empty_token(CtCtx *cx, Pos at, CtVal *out) {
    CtVal *v = ctv_new(cx, CV_TOKEN);

    v->as.tok.cat = 0;
    v->as.tok.pos = at;
    *out = *v;
}

static int bi_static_assert(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *cond = call->nargs > 0 ? call->args[0] : NULL;
    const CtVal *msg = call->nargs > 1 ? call->args[1] : NULL;
    const Node *node;
    HirExpr *he;
    const CtVal *val = NULL;

    /* Fuel (the audit of the meta paths): the condition's evaluation charges
       its own steps through ct_eval_expr_ct, but the intrinsic's own work --
       building the condition and, on failure, rendering its text -- is real
       too, so the entry costs a step like every other intrinsic entry. */
    if (ct_step(cx, call->pos))
        return 1;
    if (!cond || cond->k != CV_TOKEN || !msg || msg->k != CV_STR) {
        ct_trap(cx, 601, call->pos,
                "static_assert(cond, msg) needs an expression and a string");
        return 1;
    }
    node = cond->as.tok.node;
    if (!node) {
        ct_trap(cx, 511, call->pos,
                "static_assert: condition has no compile-time value");
        return 1;
    }
    /* The condition was written where the call is, so it resolves at the
       token's definition site: a `comptime fn` body's block when the call is in one,
       the caller's scope when it is the macro's argument (Q152).

       hir_expr, not ct_hir_expr_unexpanded (CM-H6): the condition is
       *evaluated*, so a `comptime fn` call inside it is a call to run -- the
       expansion path is what gives ok_g_type_of's
       `static_assert(name_of(boom()) == "i32", ...)` its meaning, where
       `name_of` is a macro that must receive `boom()` as syntax and
       `type_of` must type it without running it.  Building the condition
       unexpanded instead makes the interpreter evaluate `boom()` on the way
       to the token-value probe in interp_call.c tok_arg, which breaks that
       fixture.  The guard belongs to the two intrinsics that read an argument
       without evaluating it (type_of, try_eval), not here. */
    he = hir_expr(cx->sema, ct_arg_scope(cx->sema, cx, cond), cx->seq, node);
    if (!he || he->kind == HX_ERR)
        return 1;
    if (ct_eval_expr_ct(cx, he, &val))
        return 1;
    if (!val) {
        ct_trap(cx, 511, ct_meta_text_pos(node),
                "static_assert: condition has no compile-time value");
        return 1;
    }
    if (val->k != CV_BOOL) {
        ct_trap(cx, 511, ct_meta_text_pos(node),
                "static_assert: condition is %s, expected bool",
                ctv_kind_name(val->k));
        return 1;
    }
    if (val->as.b) {
        empty_token(cx, call->pos, out);
        return 0;
    }
    {
        CtVal text;

        if (ct_step(cx, ct_meta_text_pos(node)))
            return 1;
        if (ct_meta_text_of(cx, cond, &text))
            return 1;
        ct_trap(cx, 601, ct_meta_text_pos(node), "%.*s: %.*s",
                (int)msg->as.s.n, msg->as.s.p,
                (int)text.as.s.n, text.as.s.p);
        return 1;
    }
}

void ct_register_meta_assert(void) {
    /* Two spellings, one intrinsic (ISS-147): `static_assert` is the item- and
       statement-position form a macro body reads naturally, `assert` the
       shorter name a library exports.  Both return the empty token, so either
       expands to nothing where it stands. */
    (void)ct_register_intrinsic("std/meta", "static_assert", bi_static_assert);
    (void)ct_register_intrinsic("std/meta", "assert", bi_static_assert);
}
