#include "meta_try.h"

#include <string.h>

#include "ct_int.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "token_int.h"

/* ISS-147: the smallest recoverable-failure entry point that works.
 *
 * The evaluator does not longjmp: every checker returns a status, so a failed
 * attempt simply unwinds back here.  What is missing to make that a *recovery*
 * is (a) the diagnostic the trap produced and (b) the latching of cx->trapping.
 * ct_catch_begin/ct_catch_end (calltrace.c) supply both: a trap met while a
 * catch is open records its message instead of reporting, and ct_catch_end
 * restores the binding mark, the block/fn/control state and cx->trapping.
 *
 * A diagnostic the compiler raised for its own reason (E600 fuel or depth, a
 * type error) grows the error count during the attempt; ct_catch_end returns
 * -1 for it and it propagates, so nothing but a genuine trap is recovered. */

/* The Option value the declared result type names: variant 0 is None, 1 Some
 * (prelude/core.craft).  The payload of Some is a CtVal, so `Option.Some(t)` is
 * the same representation the evaluator builds for `Option.Some(1)`. */
static void put_option(CtCtx *cx, CtVal *out, bool some, const CtVal *payload) {
    CtVal *el = NULL;

    if (some) {
        el = ctv_copy(cx, payload);
        out->k = CV_ENUM;
        out->as.agg.def = wk_get(cx->sema, WK_OPTION);
        out->as.agg.variant = 1;
        out->as.agg.n = 1;
        out->as.agg.v = el;
    } else {
        out->k = CV_ENUM;
        out->as.agg.def = wk_get(cx->sema, WK_OPTION);
        out->as.agg.variant = 0;
        out->as.agg.n = 0;
        out->as.agg.v = NULL;
    }
}

static int bi_try_eval(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs > 0 ? call->args[0] : NULL;
    const Node *node;
    HirExpr *he;
    const CtVal *res = NULL;
    const CtVal *payload;
    int rc, st;

    if (!v || v->k != CV_TOKEN || !v->as.tok.node) {
        ct_trap(cx, 308, call->pos, "try_eval() needs an expression argument");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    node = v->as.tok.node;
    /* Building the argument is ordinary resolution: a name that does not
       resolve is a diagnostic the macro author has to fix, not a trap the
       macro can handle.  It resolves at the token's definition site (Q152), so
       `try_eval(x)` in a `comptime fn` body sees that body's parameters. */
    he = ct_hir_expr_unexpanded(cx->sema, ct_arg_scope(cx->sema, cx, v), cx->seq, node);
    if (!he || he->kind == HX_ERR)
        return 1;

    if (!ct_catch_begin(cx)) {
        ct_trap(cx, 601, call->pos, "try_eval() cannot nest that deeply");
        return 1;
    }
    rc = ct_eval_expr_ct(cx, he, &res);
    st = ct_catch_end(cx, rc);
    if (st < 0)
        return 1;                      /* a diagnostic the compiler keeps */
    if (st > 0) {
        put_option(cx, out, false, NULL);
        return 0;
    }
    /* Success: a real token value is handed back; any other value is reported
       by the syntax that produced it, which is what a splice can carry. */
    payload = res && res->k == CV_TOKEN ? res : v;
    cx->has_last_error = false;
    put_option(cx, out, true, payload);
    return 0;
}

static int bi_last_error(CtCtx *cx, const CtCall *call, CtVal *out) {
    const char *p = cx->has_last_error ? cx->last_error : "";
    size_t n = strlen(p);
    char *b;

    if (ct_step(cx, call->pos))
        return 1;
    for (size_t i = 0; i < n / 64; i++)
        if (ct_step(cx, call->pos))
            return 1;
    b = arena_alloc(cx->sema->arena, n + 1);
    memcpy(b, p, n + 1);
    out->k = CV_STR;
    out->as.s.p = b;
    out->as.s.n = n;
    return 0;
}

void ct_register_meta_try(void) {
    (void)ct_register_intrinsic("std/meta", "try_eval", bi_try_eval);
    (void)ct_register_intrinsic("std/meta", "last_error", bi_last_error);
}
