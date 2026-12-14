#include "ct_int.h"

#include "sema/sema.h"
#include "sema/resolve.h"

/* interp_expr.c, the interpreter's entry point for an expression whose
 * position has a known type: a `const`'s declared type is the expectation its
 * initialiser is read with, so a literal in it takes that primitive type
 * (CT-H4).  Declared here rather than in ct_int.h on purpose: nothing outside
 * the interpreter evaluates a body expression. */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);
/* expand_call.c: the steps the current expansion tree has spent.  Compile-time
 * work a build-time expansion did is otherwise invisible to g_steps, and it is
 * the common case -- a `const` whose initialiser is a `fn @` call is folded
 * before ct_eval_const ever sees it, so the driver's evaluation spends one
 * step on the folded node.  `--stats` therefore reports both counters.
 * Declared here rather than in ct_int.h because that header is frozen for
 * this batch (d20). */
uint64_t ct_expand_steps_total(void);

static uint64_t g_steps;
static uint32_t g_consts;

int ct_eval_const(Sema *s, HirDef *cnst, const CtVal **out) {
    CtCtx *cx;
    int rc;

    if (!cnst || cnst->kind != DK_CONST) {
        *out = NULL;
        return 1;
    }
    if (cnst->as.cnst.cval) {
        *out = cnst->as.cnst.cval;
        return 0;
    }
    if (cnst->state == DS_EVALUATING) {
        sema_diag(s, SEV_ERROR, 606, cnst->pos, 0, "constant '%s' depends on itself",
                  intern_str(s->in, cnst->name, NULL));
        cnst->state = DS_ERROR;
        return 1;
    }
    cx = ct_ctx_new(s, cnst->unit, cnst->unit ? cnst->unit->scope : NULL, UINT32_MAX);
    cnst->state = DS_EVALUATING;
    {
        const CtVal *v = NULL;

        rc = ct_eval_expr_want(cx, cnst->as.cnst.init, cnst->as.cnst.ty, &v);
        g_steps += cx->steps;
        g_consts++;
        if (rc == 0) {
            cnst->as.cnst.cval = v;
            cnst->state = DS_VALUE_DONE;
            *out = v;
        } else {
            cnst->state = DS_ERROR;
        }
    }
    ct_ctx_free(cx);
    return rc;
}

void ct_stats(uint64_t *steps, uint32_t *consts) {
    if (steps)
        *steps = g_steps + ct_expand_steps_total();
    if (consts)
        *consts = g_consts;
}

int ct_eval_u64(Sema *s, const HirExpr *e, uint64_t *out) {
    CtCtx *cx = ct_ctx_new(s, NULL, NULL, UINT32_MAX);
    const CtVal *v = NULL;
    int rc = ct_eval_expr_ct(cx, e, &v);

    if (rc == 0 && v && v->k == CV_INT)
        *out = (uint64_t)v->as.i;
    else
        rc = 1;
    ct_ctx_free(cx);
    return rc;
}
