/* Ownership dataflow driver (spec/borrow-checker.md §10.1-§10.3, §10.7,
 * §10.12 phase 2; compiler/docs/sir.md "Ownership dataflow").
 *
 * `moves_run` computes the forward fixed point of `OwnState` over the
 * reachable CFG blocks in reverse postorder:
 *
 *   - every block entry starts from the join of its reachable predecessors'
 *     exit states (`OwnInfo.entry`); unreachable blocks do not contribute;
 *   - a tracked local starts `Owned` at function entry when it is an
 *     argument (`LF_ARG`), and `None` otherwise;
 *   - `OwnInfo.move_site` carries the provenance (the move/release point)
 *     beside a `Moved`/`Freed` state;
 *   - the entry edge is joined with any edge that jumps back to the entry.
 *
 * The iterations run with diagnostics off (`OwnCx.report == false`).  Once
 * the state table is stable, one final replay of every reachable block in
 * block order reports the E002/E012 diagnostics deterministically, with the
 * `(local, move site)` dedupe of moves_xfer.c.
 *
 * A later pass (elaboration, b14) replays blocks with `own_xfer_block` and
 * uses `own_edge_inserts_drop` to find the Q82 inserted-drop edges; the
 * scratch `OwnCx.out`/`out_site` tables are released when this pass returns. */

#include <stdlib.h>
#include <string.h>

#include "own_int.h"

static uint32_t moves_max_succs(const SirBody *b) {
    uint32_t i, m = 1;

    for (i = 0; i < b->nblocks; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t->kind == TM_SWITCH) {
            uint32_t n = t->u.sw.ncase + 1u;

            if (t->u.sw.otherwise != SIR_NONE)
                n++;
            if (n > m)
                m = n;
        }
    }
    return m;
}

static void moves_clear_own(const SirBody *b, OwnInfo *own) {
    size_t n, i;

    if (!b || !own || !own->entry)
        return;
    n = (size_t)b->nblocks * (size_t)b->nlocals;
    for (i = 0; i < n; i++) {
        own->entry[i] = OS_NONE;
        if (own->move_site)
            own->move_site[i] = SIR_NONE;
    }
}

int moves_run(CheckCx *cx, SirBody *b, OwnInfo *own) {
    OwnCx oc;
    SirBlock *order = NULL, *succ = NULL;
    uint8_t *has = NULL;
    uint32_t norder = 0, msucc, i, nloc;
    int errs = 0;
    bool changed;

    if (!b || !own || !own->entry || !b->nblocks || !b->nlocals)
        return 0;
    if (b->entry == SIR_NONE || b->entry >= b->nblocks)
        return 0;
    if (!own_ctx_init(&oc, cx, b, own))
        return 0;
    if (!oc.out || !oc.out_site || !oc.reach) {
        own_ctx_free(&oc);
        return 0;
    }
    moves_clear_own(b, own);

    /* Mark back-edge targets so hand-built loops get the loop-header wording
     * even when the builder did not stamp BF_LOOP_HEADER. */
    sir_mark_loop_headers(b);

    nloc = b->nlocals;
    order = (SirBlock *)xmalloc((size_t)b->nblocks * sizeof *order);
    sir_rpo(b, order, &norder);
    if (norder == 0) {
        free(order);
        own_ctx_free(&oc);
        return 0;
    }
    for (i = 0; i < norder; i++)
        oc.reach[order[i]] = 1;

    has = (uint8_t *)xcalloc(b->nblocks, 1);
    msucc = moves_max_succs(b);
    succ = (SirBlock *)xcalloc(msucc ? msucc : 1, sizeof *succ);

    /* Function entry states: arguments are Owned, everything else None. */
    {
        size_t base = (size_t)b->entry * (size_t)nloc;

        own_state_init(&oc, &own->entry[base],
                       own->move_site ? &own->move_site[base] : NULL);
        has[b->entry] = 1;
    }

    /* Forward fixed point in reverse postorder.  Diagnostics are off until
       the states are stable; the final replay below reports them once. */
    oc.report = false;
    do {
        changed = false;
        for (i = 0; i < norder; i++) {
            SirBlock blk = order[i];
            size_t base;
            uint32_t ns, j;

            if (!has[blk])
                continue;
            base = (size_t)blk * (size_t)nloc;
            own_xfer_block(&oc, blk, &own->entry[base],
                           own->move_site ? &own->move_site[base] : NULL,
                           &oc.out[base], &oc.out_site[base]);
            ns = sir_succs(b, blk, succ);
            for (j = 0; j < ns && j < msucc; j++) {
                SirBlock to = succ[j];
                size_t tbase;
                uint32_t l;

                if (to >= b->nblocks)
                    continue;
                tbase = (size_t)to * (size_t)nloc;
                if (!has[to]) {
                    memcpy(&own->entry[tbase], &oc.out[base],
                           (size_t)nloc * sizeof *own->entry);
                    if (own->move_site)
                        memcpy(&own->move_site[tbase], &oc.out_site[base],
                               (size_t)nloc * sizeof *own->move_site);
                    has[to] = 1;
                    changed = true;
                    continue;
                }
                for (l = 0; l < nloc; l++) {
                    if (own_join_merge(&own->entry[tbase + l],
                                       own->move_site ? &own->move_site[tbase + l] : NULL,
                                       oc.out[base + l], oc.out_site[base + l]))
                        changed = true;
                }
            }
        }
    } while (changed);

    /* Final reporting replay in block order. */
    oc.report = true;
    for (i = 0; i < b->nblocks; i++) {
        size_t base;

        if (!has[i])
            continue;
        base = (size_t)i * (size_t)nloc;
        own_xfer_block(&oc, i, &own->entry[base],
                       own->move_site ? &own->move_site[base] : NULL,
                       &oc.out[base], &oc.out_site[base]);
    }
    errs = (int)oc.nerr;

    free(succ);
    free(has);
    free(order);
    own_ctx_free(&oc);
    return errs;
}
