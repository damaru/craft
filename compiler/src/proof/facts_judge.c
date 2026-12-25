#include "facts_judge.h"

#include <string.h>

static Deriv *mk_deriv(Arena *ar, DRule r, CId term, bool val,
                       Deriv *k0, Deriv *k1, const CFact *leaf) {
    Deriv *d = (Deriv *)arena_alloc(ar, sizeof *d);
    d->r = r;
    d->term = term;
    d->val = val;
    d->kid[0] = k0;
    d->kid[1] = k1;
    d->leaf = leaf;
    return d;
}

static bool fact_has_cmp(const Core *c, const CFact *G, uint32_t n,
                         COp op, CId lhs, CId rhs, bool want) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        const CNode *fn = core_get(c, G[i].term);
        if (!fn || fn->k != CK_PRIM || fn->n != 2)
            continue;
        if (fn->op == op && fn->kid[0] == lhs && fn->kid[1] == rhs && G[i].val == want)
            return true;
        /* Equivalent flipped comparisons */
        if (op == OP_GT && fn->op == OP_LT && fn->kid[0] == rhs && fn->kid[1] == lhs && G[i].val == want)
            return true;
        if (op == OP_LT && fn->op == OP_GT && fn->kid[0] == rhs && fn->kid[1] == lhs && G[i].val == want)
            return true;
        /* Negated equality / inequality equivalences: !(a == b) <=> (a != b) */
        if (op == OP_NE && fn->op == OP_EQ && fn->kid[0] == lhs && fn->kid[1] == rhs && G[i].val == !want)
            return true;
        if (op == OP_EQ && fn->op == OP_NE && fn->kid[0] == lhs && fn->kid[1] == rhs && G[i].val == !want)
            return true;
        /* For unsigned, a != 0 or !(a == 0) implies a > 0 */
        if (op == OP_GT && want) {
            const CNode *rn = core_get(c, rhs);
            if (rn && rn->k == CK_LIT_INT && rn->lit == 0) {
                if (fn->op == OP_NE && fn->kid[0] == lhs && fn->kid[1] == rhs && G[i].val)
                    return true;
                if (fn->op == OP_EQ && fn->kid[0] == lhs && fn->kid[1] == rhs && !G[i].val)
                    return true;
            }
        }
    }
    return false;
}

static bool is_pos_const(const Core *c, CId id, uint64_t min_val) {
    const CNode *nd = core_get(c, id);
    return nd && nd->k == CK_LIT_INT && nd->lit >= min_val;
}

static bool is_known_pos(const Core *c, const CFact *G, uint32_t n, CId x) {
    uint32_t i;

    if (is_pos_const(c, x, 1))
        return true;
    for (i = 0; i < n; i++) {
        const CNode *fn = core_get(c, G[i].term);
        if (!fn || fn->k != CK_PRIM || fn->n != 2)
            continue;
        if (fn->kid[0] == x) {
            const CNode *rn = core_get(c, fn->kid[1]);
            if (rn && rn->k == CK_LIT_INT && rn->lit == 0) {
                if ((fn->op == OP_GT && G[i].val) ||
                    (fn->op == OP_NE && G[i].val) ||
                    (fn->op == OP_EQ && !G[i].val) ||
                    (fn->op == OP_LE && !G[i].val))
                    return true;
            }
        }
    }
    return false;
}

/* Try the 5 fuel-free monotonicity rules for `lhs < rhs` (want == true). */
static Deriv *try_mono_lt(Arena *ar, Core *c, const CFact *G, uint32_t n, CId e, CId lhs, CId rhs) {
    const CNode *ln = core_get(c, lhs);
    const CNode *rn = core_get(c, rhs);

    if (!ln)
        return NULL;

    /* Rule 1: Strict step subtraction: (a - d) < a when a > 0 && d > 0 */
    if (ln->k == CK_PRIM && ln->op == OP_SUB && ln->n == 2 && ln->kid[0] == rhs) {
        CId a = rhs, d = ln->kid[1];
        if (is_known_pos(c, G, n, a) && is_known_pos(c, G, n, d))
            return mk_deriv(ar, DR_MONO_SUB, e, true, NULL, NULL, NULL);
    }

    /* Rule 2 & Rule 3: Interval shrink when rhs is (hi - lo):
     * - Rule 2: (n - (i + d)) < (n - i) when i < n && d > 0
     * - Rule 3a: (mid - lo) < (hi - lo) when mid < hi
     * - Rule 3b: (hi - (mid + 1)) < (hi - lo) when lo <= mid && mid < hi (or lo < hi) */
    if (ln->k == CK_PRIM && ln->op == OP_SUB && ln->n == 2 &&
        rn && rn->k == CK_PRIM && rn->op == OP_SUB && rn->n == 2) {
        CId l_hi = ln->kid[0], l_lo = ln->kid[1];
        CId r_hi = rn->kid[0], r_lo = rn->kid[1];

        /* Rule 2: l_hi == r_hi && l_lo == (r_lo + d) && r_lo < r_hi && d > 0 */
        if (l_hi == r_hi) {
            const CNode *lln = core_get(c, l_lo);
            if (lln && lln->k == CK_PRIM && lln->op == OP_ADD && lln->n == 2 &&
                lln->kid[0] == r_lo && is_known_pos(c, G, n, lln->kid[1]) &&
                fact_has_cmp(c, G, n, OP_LT, r_lo, r_hi, true))
                return mk_deriv(ar, DR_MONO_ADD, e, true, NULL, NULL, NULL);
            /* Rule 3b: l_hi == r_hi && l_lo == (mid + 1) && (r_lo < mid || r_lo <= mid) && mid < r_hi */
            if (lln && lln->k == CK_PRIM && lln->op == OP_ADD && lln->n == 2 &&
                is_pos_const(c, lln->kid[1], 1)) {
                CId mid = lln->kid[0];
                if ((fact_has_cmp(c, G, n, OP_LE, r_lo, mid, true) ||
                     fact_has_cmp(c, G, n, OP_LT, r_lo, mid, true)) &&
                    fact_has_cmp(c, G, n, OP_LT, mid, r_hi, true))
                    return mk_deriv(ar, DR_MONO_INTERVAL, e, true, NULL, NULL, NULL);
            }
            /* Two-pointer / general lower-bound raise: r_lo < l_lo && r_lo < r_hi */
            if (fact_has_cmp(c, G, n, OP_LT, r_lo, l_lo, true) &&
                fact_has_cmp(c, G, n, OP_LT, r_lo, r_hi, true))
                return mk_deriv(ar, DR_MONO_INTERVAL, e, true, NULL, NULL, NULL);
        }
        /* Rule 3a: l_lo == r_lo && l_hi < r_hi */
        if (l_lo == r_lo && fact_has_cmp(c, G, n, OP_LT, l_hi, r_hi, true))
            return mk_deriv(ar, DR_MONO_INTERVAL, e, true, NULL, NULL, NULL);
    }

    /* Rule 4: Division / right-shift shrink: (x / k) < x (k > 1), (x >> s) < x (s > 0) */
    if (ln->k == CK_PRIM && ln->n == 2 && ln->kid[0] == rhs && is_known_pos(c, G, n, rhs)) {
        if (ln->op == OP_DIV && is_pos_const(c, ln->kid[1], 2))
            return mk_deriv(ar, DR_MONO_DIV_SHR, e, true, NULL, NULL, NULL);
        if (ln->op == OP_SHR && is_known_pos(c, G, n, ln->kid[1]))
            return mk_deriv(ar, DR_MONO_DIV_SHR, e, true, NULL, NULL, NULL);
    }

    /* Rule 5: Modulo shrink: (a % b) < b when b > 0 */
    if (ln->k == CK_PRIM && ln->op == OP_REM && ln->n == 2 &&
        ln->kid[1] == rhs && is_known_pos(c, G, n, rhs))
        return mk_deriv(ar, DR_MONO_MOD, e, true, NULL, NULL, NULL);

    return NULL;
}

Deriv *facts_judge(Arena *ar, Core *c, const CFact *G, uint32_t n, CId e, bool want) {
    const CNode *nd = core_get(c, e);
    uint32_t i;

    if (!nd)
        return NULL;

    /* Rule DR_CLOSED: literal boolean */
    if (nd->k == CK_LIT_BOOL)
        return ((nd->lit != 0) == want) ? mk_deriv(ar, DR_CLOSED, e, want, NULL, NULL, NULL) : NULL;

    /* Rule DR_FACT: exact lookup in G */
    for (i = 0; i < n; i++) {
        if (G[i].term == e && G[i].val == want)
            return mk_deriv(ar, DR_FACT, e, want, NULL, NULL, &G[i]);
    }

    if (nd->k == CK_PRIM) {
        /* Rule DR_NOT */
        if (nd->op == OP_NOT && nd->n == 1) {
            Deriv *sub = facts_judge(ar, c, G, n, nd->kid[0], !want);
            return sub ? mk_deriv(ar, DR_NOT, e, want, sub, NULL, NULL) : NULL;
        }
        /* Rule DR_AND */
        if (nd->op == OP_LAND && nd->n == 2) {
            if (want) {
                Deriv *d0 = facts_judge(ar, c, G, n, nd->kid[0], true);
                Deriv *d1 = d0 ? facts_judge(ar, c, G, n, nd->kid[1], true) : NULL;
                return d1 ? mk_deriv(ar, DR_AND, e, true, d0, d1, NULL) : NULL;
            } else {
                Deriv *d0 = facts_judge(ar, c, G, n, nd->kid[0], false);
                if (d0) return mk_deriv(ar, DR_AND, e, false, d0, NULL, NULL);
                Deriv *d1 = facts_judge(ar, c, G, n, nd->kid[1], false);
                return d1 ? mk_deriv(ar, DR_AND, e, false, d1, NULL, NULL) : NULL;
            }
        }
        /* Rule DR_OR */
        if (nd->op == OP_LOR && nd->n == 2) {
            if (want) {
                Deriv *d0 = facts_judge(ar, c, G, n, nd->kid[0], true);
                if (d0) return mk_deriv(ar, DR_OR, e, true, d0, NULL, NULL);
                Deriv *d1 = facts_judge(ar, c, G, n, nd->kid[1], true);
                return d1 ? mk_deriv(ar, DR_OR, e, true, d1, NULL, NULL) : NULL;
            } else {
                Deriv *d0 = facts_judge(ar, c, G, n, nd->kid[0], false);
                Deriv *d1 = d0 ? facts_judge(ar, c, G, n, nd->kid[1], false) : NULL;
                return d1 ? mk_deriv(ar, DR_OR, e, false, d0, d1, NULL) : NULL;
            }
        }
        /* Rule DR_EQBOOL */
        if (nd->op == OP_EQ && nd->n == 2) {
            Deriv *a = facts_judge(ar, c, G, n, nd->kid[0], true);
            Deriv *b = a ? facts_judge(ar, c, G, n, nd->kid[1], want) : NULL;
            if (b) return mk_deriv(ar, DR_EQBOOL, e, want, a, b, NULL);
            a = facts_judge(ar, c, G, n, nd->kid[0], false);
            b = a ? facts_judge(ar, c, G, n, nd->kid[1], !want) : NULL;
            if (b) return mk_deriv(ar, DR_EQBOOL, e, want, a, b, NULL);
        }
        /* Direct negated equality / inequality equivalence: !(a == b) <=> (a != b) */
        if ((nd->op == OP_NE || nd->op == OP_EQ) && nd->n == 2) {
            COp dual = (nd->op == OP_NE) ? OP_EQ : OP_NE;
            for (i = 0; i < n; i++) {
                const CNode *fn = core_get(c, G[i].term);
                if (fn && fn->k == CK_PRIM && fn->n == 2 && fn->op == dual &&
                    G[i].val == !want &&
                    ((fn->kid[0] == nd->kid[0] && fn->kid[1] == nd->kid[1]) ||
                     (fn->kid[0] == nd->kid[1] && fn->kid[1] == nd->kid[0])))
                    return mk_deriv(ar, DR_FACT, e, want, NULL, NULL, &G[i]);
            }
        }
        /* 5 general monotonicity rules for m1 < m0 */
        if (want && nd->op == OP_LT && nd->n == 2)
            return try_mono_lt(ar, c, G, n, e, nd->kid[0], nd->kid[1]);
        if (want && nd->op == OP_GT && nd->n == 2)
            return try_mono_lt(ar, c, G, n, e, nd->kid[1], nd->kid[0]);
    }
    return NULL;
}
