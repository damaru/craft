#include "ct_int.h"

#include "sema/sema.h"

static bool lit_equal(const CtVal *a, const CtVal *b) {
    return ctv_eq(a, b);
}

/* The declaration index of a variant inside its parent enum -- the number a
 * CV_ENUM value carries (interp_expr.c's variant_index builds the values). */
static uint32_t variant_index(const HirDef *v) {
    const HirDef *en = v ? v->parent : NULL;

    if (!en || en->kind != DK_ENUM)
        return 0;
    for (uint32_t i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] == v)
            return i;
    return 0;
}

/* The diagnostic a top-level pattern mismatch gets, per shape; the codes are
 * the interpreter's existing ones (E601). */
static const char *mismatch_msg(const HirPat *p) {
    switch (p->kind) {
    case HP_VARIANT: return "variant pattern does not match";
    case HP_RANGE: return "range pattern does not match";
    default: return "pattern does not match";
    }
}

/* Pattern matching is tri-state: 1 matched, 0 does not match, -1 failed with a
 * diagnostic already recorded (a trap, exhausted fuel, a pattern shape the
 * interpreter cannot read).  HP_OR needs the difference: a plain mismatch means
 * "try the next alternative", a failure must stop the match.  Before CT (the
 * HP_OR row of the CT review) a mismatch reported a trap and the OR cleared
 * `cx->trapping` after every failed alternative, so an E600 fuel exhaustion or
 * any other trap raised inside the first alternative was reset and the
 * interpreter carried on as if nothing had happened -- the diagnostic was
 * recorded, the flag said all was well, and a later E600 the caller expected
 * was never seen. */
static int pat_match(CtCtx *cx, const HirPat *p, const CtVal *v) {
    if (!p)
        return 1;
    switch (p->kind) {
    case HP_WILD:
        return 1;
    case HP_BIND:
        ct_bind(cx, p->def, v);
        return 1;
    case HP_LIT: {
        const CtVal *lit = NULL;

        if (!p->lit || ct_eval_expr_ct(cx, p->lit, &lit))
            return -1;
        return lit_equal(lit, v) ? 1 : 0;
    }
    case HP_TUPLE:
        if (!v || (v->k != CV_TUPLE && v->k != CV_ARRAY))
            return 0;
        for (uint32_t i = 0; i < p->n && i < v->as.arr.n; i++) {
            int r = pat_match(cx, p->kids[i], &v->as.arr.v[i]);

            if (r <= 0)
                return r;
        }
        return 1;
    case HP_VARIANT: {
        const HirDef *en;

        /* HP_VARIANT's def is the DK_VARIANT item (lower/view.h), while a
         * CV_ENUM value carries its parent ENUM declaration and the variant's
         * declaration index (interp_expr.c's eval_name_value and
         * eval_variant_ctor).  Comparing the two defs directly -- a DK_ENUM
         * against a DK_VARIANT -- could never hold, so every variant pattern
         * mismatched.  Compare the parent and the variant index instead. */
        if (!v || v->k != CV_ENUM)
            return 0;
        if (!p->def || p->def->kind != DK_VARIANT || !p->def->parent) {
            ct_trap(cx, 601, p->pos, "variant pattern without a declaration");
            return -1;
        }
        en = p->def->parent;
        if (v->as.agg.def != en || v->as.agg.variant != variant_index(p->def))
            return 0;
        for (uint32_t i = 0; i < p->n && i < v->as.agg.n; i++) {
            int r = pat_match(cx, p->kids[i], &v->as.agg.v[i]);

            if (r <= 0)
                return r;
        }
        return 1;
    }
    case HP_OR:
        /* Nothing here touches cx->trapping.  A plain mismatch does not set it
         * (pat_match returns 0 and reports nothing), so no alternative has to
         * clear it, and a flag raised by a real failure inside an alternative
         * survives the whole match. */
        for (uint32_t i = 0; i < p->n; i++) {
            uint32_t mark = ct_bind_mark(cx);
            int r = pat_match(cx, p->kids[i], v);

            if (r == 1)
                return 1;
            ct_bind_release(cx, mark);
            if (r < 0)
                return -1;
        }
        return 0;
    case HP_RANGE: {
        const CtVal *lo = NULL, *hi = NULL;
        CtVal *lt = NULL, *gt = NULL;

        if (!p->lit || !p->lit2 || ct_eval_expr_ct(cx, p->lit, &lo) ||
            ct_eval_expr_ct(cx, p->lit2, &hi))
            return -1;
        if (!v || v->k != CV_INT)
            return 0;
        /* Compare as integers of the value's type (two's complement, unsigned
         * where the type is unsigned) rather than on the raw slots. */
        if (ct_arith_bin(cx, BIN_LT, v, lo, p->pos, &lt) ||
            ct_arith_bin(cx, BIN_GT, v, hi, p->pos, &gt))
            return -1;
        if (!lt || !gt)
            return -1;
        return (lt->as.b || gt->as.b) ? 0 : 1;
    }
    default:
        ct_trap(cx, 601, p->pos, "pattern kind %u is not supported in compile-time code yet",
                p->kind);
        return -1;
    }
}

int ct_bind_pat(CtCtx *cx, const HirPat *p, const CtVal *v) {
    int r = pat_match(cx, p, v);

    if (r > 0)
        return 0;
    if (r < 0)
        return 1;                       /* a diagnostic was already reported */
    ct_trap(cx, 601, p->pos, "%s", mismatch_msg(p));
    return 1;
}
