/* match typing (M3c C07).
 *
 * `match` exists in two shapes: as a statement (no value) and as a value
 * whose arms must agree on a type.  Patterns are checked by C02-C05 through
 * PatCx; exhaustiveness and arm reachability are NOT reimplemented here --
 * the arms are lowered to DArm and handed to the existing engine
 * (pat_analyze in pat_report.c over pat_ctor.c/pat_matrix.c), which reports
 * E302/E303/E322 through pat_report.
 */
#include <stdlib.h>

#include "sema/pat_int.h"

#include "base/arena.h"
#include "base/codes.h"
#include "sema/sema.h"
#include "sema/scope.h"
#include "sema/tc.h"
#include "sema/tc_chain.h"

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

/* Same syntactic divergence test ctl_if.c uses: a branch that ends in a
   return/break/continue/goto, a diverging call, or a nested if whose arms
   both diverge. */
static bool stmt_diverges(Tc *tc, const HirStmt *st);

/* loop.c's answer for a loop or a label chain around one (§10.3), tri-state:
   1 = no exit edge, 0 = has one, -1 = not a loop. */
int tc_loop_diverges(const HirStmt *st, const HirDef *label);

static bool block_diverges(Tc *tc, const HirBlock *b) {
    return b && b->stmts.n && stmt_diverges(tc, b->stmts.v[b->stmts.n - 1]);
}

static bool expr_diverges(Tc *tc, const HirExpr *e) {
    if (!e)
        return false;
    if (tc_expr_diverges(tc, e))
        return true;
    switch (e->kind) {
    case HX_IF:
        return expr_diverges(tc, e->b) && expr_diverges(tc, e->c);
    case HX_BLOCK:
        return block_diverges(tc, e->block);
    case HX_MATCH: {
        uint32_t i;

        if (!e->narms)
            return false;
        for (i = 0; i < e->narms; i++)
            if (!expr_diverges(tc, e->arms[i].body))
                return false;
        return true;
    }
    default:
        return false;
    }
}

static bool stmt_diverges(Tc *tc, const HirStmt *st) {
    if (!st)
        return false;
    switch (st->kind) {
    case HS_RETURN:
    case HS_BREAK:
    case HS_CONTINUE:
    case HS_GOTO:
        return true;
    case HS_EXPR:
        return expr_diverges(tc, st->e);
    case HS_BLOCK:
    case HS_UNSAFE:
        return block_diverges(tc, st->then);
    case HS_LABEL: {
        int d = tc_loop_diverges(st, NULL);

        return d >= 0 ? d != 0 : block_diverges(tc, st->then);
    }
    case HS_WHILE:
    case HS_FOR:
        return tc_loop_diverges(st, NULL) > 0;
    case HS_IF:
        return st->els && block_diverges(tc, st->then) &&
               block_diverges(tc, st->els);
    default:
        return false;
    }
}

static const Type *join(Tc *tc, const Type *a, const Type *b, Pos at) {
    if (!a)
        return b;
    if (!b)
        return a;
    if (has_err(a))
        return a;
    if (has_err(b))
        return b;
    if (a == b || a->shape == b->shape)
        return a;
    if (tc->infer) {
        if (tc_unify(tc, a, b, (InferOrigin){ at, "match arm" }))
            return ty_prune(b);
        return ty_err(tc->tctx);
    }
    return tc_err(tc, at, E_300, "match arms have different types");
}

static bool pat_is_default(const DPat *p) {
    return p && p->k == DP_WILD;
}

static const Type *void_ty(Tc *tc) {
    return ty_prim(tc->tctx, P_VOID);
}

const Type *check_match(Tc *tc, HirExpr *e, const Expect *ex) {
    Expect sx = { NULL, CX_EXCL };
    Expect bex;
    const Type *scrut, *res = NULL;
    DArm *darms;
    PatResult pr;
    Arena *a;
    uint32_t i;
    bool value;
    bool all_diverge = true;
    bool have_value = false;

    if (!e)
        return NULL;
    scrut = ty_prune(check_expr(tc, e->a, &sx));
    if (has_err(scrut)) {
        e->ty = scrut;
        return scrut;
    }
    if (!e->narms) {
        e->ty = has_err(scrut) ? scrut : ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300, "match has no arms");
    }

    a = tyctx_arena(tc->tctx);
    darms = arena_alloc(a, e->narms * sizeof *darms);
    value = !(ex && ex->ty && ty_is_prim(ty_prune(ex->ty), P_VOID));

    bex.ty = ex ? ex->ty : NULL;
    bex.cx = CX_VALUE;

    for (i = 0; i < e->narms; i++) {
        HirArm *arm = &e->arms[i];
        PatBinds binds = { 0 };
        PatCx cx;
        const Type *bt;
        uint32_t j;
        bool diverges;

        cx.tc = tc;
        cx.scrut = scrut;
        /* BM_VALUE, not pat_bind_mode(scrut): pat_check owns the peel of one
           leading borrow from the scrutinee (Q124).  Pre-setting the mode made
           its peel unreachable, so `match &s` kept `ref(T)` as the pattern
           type: a binder became `ref(ref(T))`, a tuple pattern was rejected
           against `ref((A, B))`, and every variant arm was typed against a
           borrow and came back unreachable. */
        cx.mode = BM_VALUE;
        cx.refutable = false;
        cx.binds = &binds;

        tc_scope_push(tc);
        (void)pat_check(&cx, arm->pat);
        for (j = 0; j < binds.v.n; j++)
            if (binds.v.v[j].var)
                tc_scope_bind(tc, binds.v.v[j].var);

        if (arm->guard) {
            const Type *g = ty_prune(check_expr(tc, arm->guard, NULL));

            if (has_err(g)) {
                /* keep going: the arm body still needs a type */
            } else if (!ty_is_prim(g, P_BOOL)) {
                /* Positioned on the guard, which has already returned from
                   check_expr and so carries its own stamp (ISS-148). */
                (void)tc_err_child(tc, arm->guard->hyg, arm->guard->pos, E_300,
                                   "match guard must be bool");
            }
        }

        bt = ty_prune(check_expr(tc, arm->body, value ? &bex : NULL));
        tc_scope_pop(tc);
        free(binds.v.v);          /* caller-owned binder list */

        if (!bt) {
            bt = ty_err(tc->tctx);
            arm->body->ty = bt;
        }
        /* Q149: an arm that cannot fall through (a return/break/continue, a
           trap, a diverging call) has no value to contribute.  Joining its
           `void` or error type with the other arms' type rejected a match
           whose first arm was `{ return 7; }` with E300 "cannot unify 'void'
           with '?0'".  It also must not become the expectation later arms are
           checked against, so bex is left alone. */
        diverges = expr_diverges(tc, arm->body);
        if (!diverges)
            all_diverge = false;

        /* Only a VALUE match unifies the arm types.  In statement position
           the arms are independent statements: `match n { 1 => { 1 }
           default => { true } }` must be accepted and yield void, so the
           join is skipped entirely (an arm's own errors are already
           reported by check_expr and are not lost by skipping it). */
        if (value && !diverges) {
            if (!have_value) {
                res = bt;
                have_value = true;
            } else if (!has_err(res)) {
                res = join(tc, res, bt, arm->body->pos);
            }
            /* The same type drives later arms so they unify against each
               other. */
            if (!has_err(bt))
                bex.ty = bt;
        }

        darms[i].pat = pat_to_dpat(tc, a, arm->pat);
        darms[i].guarded = arm->guard != NULL;
        darms[i].is_default = pat_is_default(darms[i].pat);
        darms[i].pos = arm->pos;
    }

    pr = pat_analyze(tc->tctx, tc->sema ? tc->sema->in : NULL,
                     tc->unit, darms, e->narms, scrut);
    pat_report(tc, e->pos, &pr);

    /* Statement position yields void: the arms are statements and their values
       are discarded (spec/language.md §8.2, §8.4), so the match has no value
       and no type to join — not even on a path where no arm produced one.
       This used to fall through to ty_err(), which made the recorded type of
       a statement `match` an *error* type: `--dump-hir` printed `: <error>`,
       and every has_err() guard downstream treats such a node as a failed
       expression instead of an ordinary void one. */
    if (!res)
        res = value ? ty_err(tc->tctx) : void_ty(tc);
    if (all_diverge) {
        res = (ex && ex->ty && !has_err(ex->ty)) ? ex->ty : void_ty(tc);
    } else if (value && ex && ex->ty && !has_err(res)) {
        res = join(tc, res, ex->ty, e->pos);
    }
    e->ty = res;
    return res;
}
