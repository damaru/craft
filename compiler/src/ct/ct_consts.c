#include "ct_int.h"
#include <string.h>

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
 * the common case -- a `const` whose initialiser is a `comptime fn` call is folded
 * before ct_eval_const ever sees it, so the driver's evaluation spends one
 * step on the folded node.  `--stats` therefore reports both counters.
 * Declared here rather than in ct_int.h because that header is frozen for
 * this batch (d20). */
uint64_t ct_expand_steps_total(void);

/* ISS-184: a float constant expression (Q119, language.md §3.2) is folded by
   ct_fold_float, not by the interpreter, and may initialize a top-level
   `const`/`var` of type f32 or f64.  The declared type is read from the
   written HirTy (following an alias to its head), the same way the
   interpreter reads primitive expectations.  Returns the width in bits
   (32/64), or 0 when the declaration is not a float primitive. */
int ct_const_float_bits(Sema *s, const HirDef *d) {
    const HirTy *t;
    const HirDef *td;
    const char *n;

    if (!s || !d || d->kind != DK_CONST)
        return 0;
    t = d->as.cnst.ty;
    if (!t || t->kind != HT_NAME || !t->def)
        return 0;
    td = t->def;
    while (td && td->kind == DK_ALIAS && td->as.alias.head)
        td = td->as.alias.head;
    if (!td || td->kind != DK_PRIM)
        return 0;
    n = intern_str(s->in, td->name, NULL);
    if (!n)
        return 0;
    if (strcmp(n, "f32") == 0)
        return 32;
    if (strcmp(n, "f64") == 0)
        return 64;
    return 0;
}

/* Validate and fold a const whose declared type is f32/f64.  There is no
   CtVal for a float (Q46: floats are outside the compile-time value subset),
   so the success leaves `cval` NULL and records DS_VALUE_DONE; the emitter
   lowers the expression itself, which keeps its C constant-expression
   spelling.  A float reaching the interpreter is still E603: eval_const_def
   refuses a float const with no cval. */
static int eval_float_const(Sema *s, HirDef *cnst, const CtVal **out) {
    int bits = ct_const_float_bits(s, cnst);
    uint64_t ieee = 0;

    *out = NULL;
    if (cnst->state == DS_VALUE_DONE)
        return 0;
    if (ct_fold_float(s, cnst->as.cnst.init, bits, &ieee) != 0) {
        cnst->state = DS_ERROR;
        return 1;
    }
    cnst->state = DS_VALUE_DONE;
    return 0;
}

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
    /* ISS-184: a float constant expression is Q119's own folding rule, not
       compile-time code; the interpreter is never asked to evaluate it. */
    if (ct_const_float_bits(s, cnst) != 0)
        return eval_float_const(s, cnst, out);
    if (cnst->state == DS_EVALUATING) {
        sema_diag(s, SEV_ERROR, 606, cnst->pos, 0, "constant '%s' depends on itself",
                  intern_str(s->in, cnst->name, NULL));
        cnst->state = DS_ERROR;
        return 1;
    }
    cx = ct_ctx_new(s, cnst->unit, cnst->unit ? cnst->unit->scope : NULL, UINT32_MAX);
    if (!cnst->as.cnst.init) {
        const CtVal *iv = NULL;
        int ir = ct_const_intrinsic(cx, cnst, &iv);

        if (ir == 0) {
            *out = iv;
            cnst->state = DS_VALUE_DONE;
            ct_ctx_free(cx);
            return 0;
        }
        if (ir < 0) {
            cnst->state = DS_ERROR;
            ct_ctx_free(cx);
            return 1;
        }
    }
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
