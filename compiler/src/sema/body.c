#include "sema/tc.h"

#include "sema/hir_core.h"
#include "sema/sema.h"

/* the per-body driver. One body owns one Infer: the parameters go
   into a fresh scope, the result type is the body's expectation, the block is
   checked, the inference state is solved and finished, sig_finish runs the E305
   and generalisation marks, and finally the unit's types are zonked. Nested
   bodies (a callee typed on demand, the generics stage's generic environments) save and
   restore the surrounding Tc state. */

static bool body_kind(DefKind k) {
    return k == DK_FN || k == DK_METHOD || k == DK_TEST;
}

static void bind_params(Tc *tc, HirDef *fn) {
    for (uint32_t i = 0; i < fn->as.fn.params.n; i++) {
        HirDef *p = fn->as.fn.params.v[i];

        if (p && p->kind == DK_PARAM)
            tc_scope_bind(tc, p);
    }
}

static bool body_done(DefState st) {
    return st == DS_BODY_RESOLVING || st == DS_BODY_DONE ||
           st == DS_VALUE_DONE || st == DS_ERROR;
}

void tc_check_fn_body(Tc *tc, HirDef *fn) {
    HirBlock *body;
    const Type *sig;
    Infer *in0;
    TcScope *sc0;
    HirUnit *u0;
    HirDef *f0;
    const Expect *ex0;
    bool ne0, us0;
    uint32_t dd0, ld0;
    int err0;
    Expect ex;

    if (!tc || !fn || !body_kind(fn->kind))
        return;
    body = fn->as.fn.body;
    if (!body || (fn->flags & DF_FOREIGN) || body_done(fn->state))
        return;

    sig = sema_sig_of(tc, fn);
    fn->state = DS_BODY_RESOLVING;

    in0 = tc->infer;
    sc0 = tc->scope;
    u0 = tc->unit;
    f0 = tc->fn;
    ex0 = tc->expect;
    ne0 = tc->no_effect;
    dd0 = tc->defer_depth;
    ld0 = tc->loop_depth;
    err0 = tc->errors;
    us0 = tc->in_unsafe;

    tc->unit = fn->unit;
    tc->fn = fn;
    tc->no_effect = false;
    tc->defer_depth = 0;
    tc->loop_depth = 0;
    /* A function body is a fresh safety context: it starts outside any
       `unsafe` block of the body that is being checked on demand, whatever
       the caller's context was (spec/language.md §8.9). */
    tc->in_unsafe = false;
    tc->infer = infer_new(tc->tctx, tc->diags);

    tc_scope_push(tc);
    bind_params(tc, fn);

    ex.ty = sig ? sig->elem : NULL;
    ex.cx = CX_VALUE;
    tc->expect = &ex;

    (void)check_block(tc, body, &ex);

    infer_solve(tc->infer);
    infer_finish(tc->infer);
    sig_finish(tc, fn);

    if (tc->tctx)
        hir_zonk(tc->tctx, fn->unit);

    fn->state = tc->errors > err0 ? DS_ERROR : DS_BODY_DONE;

    infer_free(tc->infer);
    while (tc->scope != sc0)
        tc_scope_pop(tc);

    tc->infer = in0;
    tc->scope = sc0;
    tc->unit = u0;
    tc->fn = f0;
    tc->expect = ex0;
    tc->no_effect = ne0;
    tc->defer_depth = dd0;
    tc->loop_depth = ld0;
    tc->in_unsafe = us0;
}
