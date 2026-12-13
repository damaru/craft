#include "ct_int.h"

#include "sema/sema.h"
#include "sema/resolve.h"

/* Evaluates the condition and returns the taken branch node (a block, or a
 * nested when).  M1 parses both branches eagerly, so the branch arrives as an
 * AST block; lazily re-parsing the untaken branch is future work. */
const Node *ct_when_branch(Sema *s, HirUnit *u, HirScope *scope, uint32_t seq,
                           const Node *when) {
    CtCtx *cx;
    HirExpr *cond;
    const CtVal *v = NULL;
    const Node *branch = NULL;

    if (!when || when->kind != NK_WHEN || !when->a)
        return NULL;
    cx = ct_ctx_new(s, u, scope, seq);
    /* hir_expr, not ct_hir_expr_unexpanded (CM-H6): the condition is
       evaluated, so a `fn @` call in it is a call to run; see the note at the
       same call in meta_assert.c.  Nothing is emitted into a context
       mid-build: the built condition is evaluated here and dropped, and the
       branches are ordinary AST blocks the caller splices as it already
       does. */
    cond = hir_expr(s, scope, seq, when->a);
    if (!cond || ct_eval_expr_ct(cx, cond, &v))
        goto out;
    if (!v || v->k != CV_BOOL) {
        sema_diag(s, SEV_ERROR, 602, node_pos(when->a), 0, "a when condition must be bool");
        goto out;
    }
    branch = v->as.b ? when->b : when->c;
    if (branch && branch->kind == NK_WHEN) {
        const Node *inner = ct_when_branch(s, u, scope, seq, branch);

        branch = inner;
    }
out:
    ct_ctx_free(cx);
    return branch;
}
