#include "ct_int.h"

#include "sema/sema.h"

static bool lit_equal(const CtVal *a, const CtVal *b) {
    return ctv_eq(a, b);
}

int ct_bind_pat(CtCtx *cx, const HirPat *p, const CtVal *v) {
    if (!p)
        return 0;
    switch (p->kind) {
    case HP_WILD:
        return 0;
    case HP_BIND:
        ct_bind(cx, p->def, v);
        return 0;
    case HP_LIT: {
        const CtVal *lit = NULL;

        if (!p->lit || ct_eval_expr_ct(cx, p->lit, &lit))
            return 1;
        if (!lit_equal(lit, v)) {
            ct_trap(cx, 601, p->pos, "pattern does not match");
            return 1;
        }
        return 0;
    }
    case HP_TUPLE:
        if (!v || (v->k != CV_TUPLE && v->k != CV_ARRAY))
            return 1;
        for (uint32_t i = 0; i < p->n && i < v->as.arr.n; i++)
            if (ct_bind_pat(cx, p->kids[i], &v->as.arr.v[i]))
                return 1;
        return 0;
    case HP_VARIANT:
        if (!v || v->k != CV_ENUM || v->as.agg.def != p->def) {
            ct_trap(cx, 601, p->pos, "variant pattern does not match");
            return 1;
        }
        for (uint32_t i = 0; i < p->n && i < v->as.agg.n; i++)
            if (ct_bind_pat(cx, p->kids[i], &v->as.agg.v[i]))
                return 1;
        return 0;
    case HP_OR:
        for (uint32_t i = 0; i < p->n; i++) {
            uint32_t mark = ct_bind_mark(cx);

            if (ct_bind_pat(cx, p->kids[i], v) == 0)
                return 0;
            ct_bind_release(cx, mark);
            cx->trapping = false;
        }
        return 1;
    case HP_RANGE: {
        const CtVal *lo = NULL, *hi = NULL;

        if (!p->lit || !p->lit2 || ct_eval_expr_ct(cx, p->lit, &lo) ||
            ct_eval_expr_ct(cx, p->lit2, &hi))
            return 1;
        if (!v || v->k != CV_INT || lo->as.i > v->as.i || hi->as.i < v->as.i) {
            ct_trap(cx, 601, p->pos, "range pattern does not match");
            return 1;
        }
        return 0;
    }
    default:
        ct_trap(cx, 601, p->pos, "pattern kind %u is not supported in compile-time code yet",
                p->kind);
        return 1;
    }
}
