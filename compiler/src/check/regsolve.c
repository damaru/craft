/* M5c c17: outlives constraint solver (spec/borrow-checker.md §10.6, §10.12
 * phase 3; compiler/docs/sir.md "Region inference" design item 5).
 *
 * `regions_solve` deduplicates `RegionCx.cons` and computes the least fixed
 * point of
 *
 *     value[longer] |= value[shorter]      for every longer: shorter
 *
 * where each `value[var]` is a bitset over the body points followed by the
 * universal end markers (`univ.c`).  The worklist starts with every
 * variable; a variable is re-enqueued only when the bits of some region that
 * reaches it changed, so a cycle converges after every element has been
 * propagated at most once per strongly connected component.
 *
 * Duplicate constraints (same longer/shorter) are removed in place keeping
 * the first occurrence, so the recorded site and reason of the first cause
 * survive for diagnostics.  Out-of-range variable ids are ignored.  The
 * function returns 0 on success (error count contract of the region pass)
 * and 1 when the body has no allocated value table. */

#include <stdlib.h>
#include <string.h>

#include "check/region.h"
#include "sir/bits.h"

/* Deduplicate CONS in place.  Returns the new constraint count. */
static uint32_t dedup_cons(RegionCx *rcx) {
    size_t i, w = 0;

    if (!rcx || !rcx->cons.v)
        return 0;
    for (i = 0; i < rcx->cons.n; i++) {
        Outlives c = rcx->cons.v[i];
        size_t k;
        bool dup = false;

        if (c.longer >= rcx->nvars || c.shorter >= rcx->nvars)
            continue;
        for (k = 0; k < w; k++) {
            if (rcx->cons.v[k].longer == c.longer &&
                rcx->cons.v[k].shorter == c.shorter) {
                dup = true;
                break;
            }
        }
        if (!dup)
            rcx->cons.v[w++] = c;
    }
    rcx->cons.n = w;
    return (uint32_t)w;
}

/* Reverse adjacency: for every source (shorter) the destination (longer)
 * regions whose value must include the source's value. */
typedef struct Adj {
    uint32_t *off;      /* [nvars + 1] CSR offsets */
    uint32_t *dst;      /* [nedge] */
} Adj;

static bool adj_build(const RegionCx *rcx, uint32_t nedge, Adj *out) {
    uint32_t n = rcx->nvars, i;

    memset(out, 0, sizeof *out);
    out->off = (uint32_t *)base_calloc_n((size_t)n + 1u, sizeof *out->off,
                                         "region solver adjacency");
    if (nedge)
        out->dst = (uint32_t *)base_calloc_n(nedge, sizeof *out->dst,
                                             "region solver edges");
    for (i = 0; i < rcx->cons.n; i++)
        out->off[rcx->cons.v[i].shorter + 1u]++;
    for (i = 0; i < n; i++)
        out->off[i + 1u] += out->off[i];
    {
        uint32_t *fill = (uint32_t *)base_calloc_n(n ? (size_t)n : 1u,
                                                   sizeof *fill,
                                                   "region solver fill");

        for (i = 0; i < rcx->cons.n; i++) {
            uint32_t s = rcx->cons.v[i].shorter;
            uint32_t pos = out->off[s] + fill[s]++;

            out->dst[pos] = rcx->cons.v[i].longer;
        }
        free(fill);
    }
    return true;
}

int regions_solve(RegionCx *rcx) {
    uint32_t i, nedge;
    Adj adj;
    uint8_t *inq;
    uint32_t *queue;
    uint32_t head = 0, tail = 0, qcap;

    if (!rcx || rcx->nvars == 0)
        return 0;
    if (!rcx->val)
        return 1;
    nedge = dedup_cons(rcx);
    adj_build(rcx, nedge, &adj);

    /* At most nvars variables are queued at one time: a variable has an
       in-queue bit so it cannot be pushed twice before it is popped. */
    if (rcx->nvars == UINT32_MAX)
        return 1;
    qcap = rcx->nvars + 1u;            /* ring with one empty slot */
    inq = (uint8_t *)base_calloc_n(rcx->nvars, 1, "region solver queue flags");
    queue = (uint32_t *)base_calloc_n(qcap, sizeof *queue,
                                      "region solver queue");
    for (i = 0; i < rcx->nvars; i++) {
        queue[tail++] = i;
        inq[i] = 1;
    }
    while (head != tail) {
        uint32_t v = queue[head];

        head++;
        if (head == qcap)
            head = 0;
        inq[v] = 0;
        for (i = adj.off[v]; i < adj.off[v + 1u]; i++) {
            uint32_t dst = adj.dst[i];

            if (!bits_or(&rcx->val[dst], &rcx->val[v]))
                continue;
            if (!inq[dst]) {
                queue[tail] = dst;
                tail++;
                if (tail == qcap)
                    tail = 0;
                inq[dst] = 1;
            }
        }
    }
    free(queue);
    free(inq);
    free(adj.off);
    free(adj.dst);
    return 0;
}
