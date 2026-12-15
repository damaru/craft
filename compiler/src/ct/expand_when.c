#include "ct_int.h"

#include "sema/sema.h"
#include "sema/resolve.h"

/* Fuel for a `when` chain (CT-C2, the audit of the meta paths).  The
 * condition is evaluated under the interpreter's ordinary budget, but each
 * link of an `else when` chain used to create its own CtCtx and so started
 * from a fresh budget: N links could spend N times the budget from a few
 * hundred bytes of source.  The chain is one unit of work -- the same rule
 * p4a applied to an expansion tree in expand_call.c -- so the steps are
 * carried down the recursion and reset only when the outermost `when`
 * finishes.
 *
 * Audited and found bounded: the expensive part of a condition is usually a
 * `comptime fn` call, which is expanded at build time and charged against that
 * call's own tree budget (expand_call.c), not this one; each `when` condition
 * is a separate tree, exactly as each top-level macro call is.  A chain link
 * no longer gets a fresh budget for the node work it does itself. */
static uint32_t g_when_depth;
static uint64_t g_when_steps;

/* Evaluates the condition and returns the taken branch node (a block, or a
 * nested when).  M1 parses both branches eagerly, so the branch arrives as an
 * AST block; lazily re-parsing the untaken branch is future work. */
const Node *ct_when_branch(Sema *s, HirUnit *u, HirScope *scope, uint32_t seq,
                           const Node *when) {
    bool root = g_when_depth == 0;
    CtCtx *cx;
    HirExpr *cond;
    const CtVal *v = NULL;
    const Node *branch = NULL;

    if (!when || when->kind != NK_WHEN || !when->a)
        return NULL;
    if (root)
        g_when_steps = 0;
    cx = ct_ctx_new(s, u, scope, seq);
    cx->steps = g_when_steps;
    /* hir_expr, not ct_hir_expr_unexpanded (CM-H6): the condition is
       evaluated, so a `comptime fn` call in it is a call to run; see the note at the
       same call in meta_assert.c.  Nothing is emitted into a context
       mid-build: the built condition is evaluated here and dropped, and the
       branches are ordinary AST blocks the caller splices as it already
       does. */
    if (ct_step(cx, node_pos(when->a)))
        goto out;
    cond = hir_expr(s, scope, seq, when->a);
    if (!cond || ct_eval_expr_ct(cx, cond, &v))
        goto out;
    if (!v || v->k != CV_BOOL) {
        sema_diag(s, SEV_ERROR, 602, node_pos(when->a), 0, "a when condition must be bool");
        goto out;
    }
    branch = v->as.b ? when->b : when->c;
    /* The link's spend is the chain's to keep before the next link inherits
       it; the recursion below is where a fresh per-level budget used to
       start. */
    g_when_steps = cx->steps;
    if (branch && branch->kind == NK_WHEN) {
        g_when_depth++;
        {
            const Node *inner = ct_when_branch(s, u, scope, seq, branch);

            branch = inner;
        }
        g_when_depth--;
    }
out:
    if (cx->steps > g_when_steps)
        g_when_steps = cx->steps;
    ct_ctx_free(cx);
    if (root)
        g_when_steps = 0;
    return branch;
}
