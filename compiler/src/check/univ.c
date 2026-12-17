/* M5c c16: universal regions, bound closure, implied bounds and end markers
 * (spec/borrow-checker.md §10.6; compiler/docs/sir.md "Region inference"
 * design items 1-2; Q76).
 *
 * Universal variables are the named lifetime parameters of the body
 * signature: `sig->nlife` (declared lifetime parameters plus the fresh ones
 * created by elision), mapped to variables 1..nlife.  Element
 * `npoints + i` is `end(i)` for lifetime index i.  The closure of the
 * signature bounds (`bound` and `implied`, both `longer: shorter`) gives each
 * universal variable all body points, its own end marker and the end markers
 * of the lifetimes it outlives.  `static` (variable 0) contains every point
 * and every end marker.
 *
 * The closure is recomputed on demand for `univ_declared_outlives` and
 * `univ_justified` so the universal check (e17) can tell an end marker that
 * was assumed from one that the solver derived. */

#include <stdlib.h>
#include <string.h>

#include "univ.h"

/* A bitset matrix of the transitive closure over N lifetime indices. */
typedef struct Closure {
    uint64_t *row;
    uint32_t n, nw;
} Closure;

static bool closure_build(const RegionCx *rcx, Closure *out) {
    const SirSig *sig;
    uint32_t n, nw, i, j, k;

    memset(out, 0, sizeof *out);
    if (!rcx || !rcx->body || !rcx->body->sig)
        return false;
    sig = rcx->body->sig;
    n = sig->nlife;
    if (n == 0)
        return true;
    nw = (n + 63u) / 64u;
    out->row = (uint64_t *)base_calloc_n((size_t)n * nw, sizeof(uint64_t),
                                         "universal closure");
    out->n = n;
    out->nw = nw;
    for (i = 0; i < n; i++)
        out->row[(size_t)i * nw + (i >> 6)] |= (uint64_t)1 << (i & 63u);
    for (i = 0; i < sig->nbound; i++) {
        uint32_t lo = sig->bound[i].longer, sh = sig->bound[i].shorter;

        if (lo < n && sh < n)
            out->row[(size_t)lo * nw + (sh >> 6)] |= (uint64_t)1 << (sh & 63u);
    }
    for (i = 0; i < sig->nimplied; i++) {
        uint32_t lo = sig->implied[i].longer, sh = sig->implied[i].shorter;

        if (lo < n && sh < n)
            out->row[(size_t)lo * nw + (sh >> 6)] |= (uint64_t)1 << (sh & 63u);
    }
    /* Transitive closure: if i reaches k, add everything k reaches. */
    for (k = 0; k < n; k++) {
        const uint64_t *rk = &out->row[(size_t)k * nw];

        for (i = 0; i < n; i++) {
            uint64_t *ri = &out->row[(size_t)i * nw];

            if (!(ri[k >> 6] & ((uint64_t)1 << (k & 63u))))
                continue;
            for (j = 0; j < nw; j++)
                ri[j] |= rk[j];
        }
    }
    return true;
}

static bool closure_has(const Closure *c, uint32_t lo, uint32_t sh) {
    if (!c || !c->row || lo >= c->n || sh >= c->n)
        return false;
    return (c->row[(size_t)lo * c->nw + (sh >> 6)] &
            ((uint64_t)1 << (sh & 63u))) != 0;
}

static void closure_free(Closure *c) {
    if (!c)
        return;
    free(c->row);
    memset(c, 0, sizeof *c);
}

uint32_t univ_count(const struct SirSig *sig) {
    return sig ? sig->nlife : 0;
}

/* Clear and fill one bitset value with the body points plus the selected
 * end markers of the closure row ROW (or all elements for static). */
static void univ_fill(RegionCx *rcx, uint32_t var, uint32_t npoints,
                      const Closure *cl, uint32_t life) {
    Bits *b;
    uint32_t i, e, nw;

    if (!rcx || !rcx->val || var >= rcx->nvars)
        return;
    b = &rcx->val[var];
    nw = (b->n + 63u) / 64u;
    if (b->w) {
        for (i = 0; i < nw; i++)
            b->w[i] = 0;
    }
    if (var == 0) {
        for (e = 0; e < rcx->nelem; e++)
            bits_set(b, e);
        return;
    }
    for (e = 0; e < npoints; e++)
        bits_set(b, e);
    if (!cl)
        return;
    for (i = 0; i < cl->n; i++)
        if (closure_has(cl, life, i))
            bits_set(b, npoints + i);
}

void univ_init(RegionCx *rcx) {
    const SirSig *sig;
    Closure cl;
    uint32_t i, npoints, nuniv;

    if (!rcx || !rcx->body)
        return;
    sig = rcx->body->sig;
    npoints = rcx->body->npoints;
    nuniv = univ_count(sig);
    if (rcx->val && rcx->nvars > 0)
        univ_fill(rcx, 0, npoints, NULL, 0);
    if (!closure_build(rcx, &cl))
        return;
    for (i = 0; i < nuniv && i + 1u < rcx->nvars; i++)
        univ_fill(rcx, i + 1u, npoints, &cl, i);
    closure_free(&cl);
}

uint32_t univ_end_elem(const RegionCx *rcx, RVar u) {
    if (!rcx || !rcx->body || u == 0 || u > rcx->nuniv)
        return SIR_NONE;
    if (rcx->body->npoints > UINT32_MAX - (u - 1u))
        return SIR_NONE;
    return rcx->body->npoints + (u - 1u);
}

RVar univ_end_var(const RegionCx *rcx, uint32_t elem) {
    uint32_t npoints;

    if (!rcx || !rcx->body)
        return SIR_NONE;
    npoints = rcx->body->npoints;
    if (elem < npoints || elem - npoints >= rcx->nuniv)
        return SIR_NONE;
    return elem - npoints + 1u;
}

RVar univ_life_var(const RegionCx *rcx, uint32_t idx) {
    if (!rcx || idx >= rcx->nuniv)
        return SIR_NONE;
    return idx + 1u;
}

RVar univ_name_var(const RegionCx *rcx, Sym name) {
    const SirSig *sig;
    uint32_t i;

    if (!rcx || !rcx->body || !name || !rcx->body->sig)
        return SIR_NONE;
    sig = rcx->body->sig;
    for (i = 0; i < sig->nlife && i < rcx->nuniv; i++)
        if (sig->life_name && sig->life_name[i] == name)
            return i + 1u;
    return SIR_NONE;
}

bool univ_declared_outlives(const RegionCx *rcx, RVar longer, RVar shorter) {
    Closure cl;
    bool ok;

    if (!rcx)
        return false;
    if (longer == 0)
        return true;                    /* static outlives every lifetime */
    if (longer > rcx->nuniv || shorter > rcx->nuniv)
        return false;
    if (longer == shorter)
        return true;
    if (shorter == 0)
        return false;
    if (!closure_build(rcx, &cl))
        return false;
    ok = closure_has(&cl, longer - 1u, shorter - 1u);
    closure_free(&cl);
    return ok;
}

bool univ_justified(const RegionCx *rcx, RVar u, uint32_t elem) {
    RVar v;

    if (!rcx || !rcx->body)
        return false;
    if (u == 0)
        return elem < rcx->nelem;
    if (u > rcx->nuniv)
        return false;
    if (elem < rcx->body->npoints)
        return true;
    v = univ_end_var(rcx, elem);
    if (v == SIR_NONE)
        return false;
    return univ_declared_outlives(rcx, u, v);
}
