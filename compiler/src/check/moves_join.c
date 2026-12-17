/* Join states and move-site provenance for the ownership dataflow
 * (spec/borrow-checker.md §10.7, Q82; compiler/docs/sir.md "Ownership
 * dataflow").
 *
 * `own_join` (own.h) is the 4x4 state lattice.  This file adds the
 * provenance that travels beside it: a `Moved` or `Freed` block-entry state
 * remembers the point that moved or released the local, and a join of an
 * `Owned` edge with a `Moved`/`Freed` edge (or two non-Owned edges) keeps
 * the site of the first non-Owned predecessor that contributed.  The
 * helper `own_edge_inserts_drop` states the Q82 inserted-drop condition for
 * elaboration, and `own_loop_provenance` recognises a provenance site that
 * came from a back-edge to a loop header so the E002 wording can name the
 * back-edge and suggest reassigning on every path. */

#include <stdlib.h>
#include <string.h>

#include "own_int.h"

const char *own_state_name(OwnState st) {
    switch (st) {
    case OS_NONE: return "none";
    case OS_OWNED: return "owned";
    case OS_FREED: return "freed";
    case OS_MOVED: return "moved";
    default: return "?";
    }
}

bool own_join_merge(OwnState *dst_state, SirPt *dst_site,
                    OwnState in_state, SirPt in_site) {
    OwnState old = dst_state ? *dst_state : OS_NONE;
    OwnState ns = own_join(old, in_state);

    if (!dst_state)
        return false;
    if (ns == old) {
        /* Same state from another edge: keep the existing provenance (the
           first non-Owned predecessor that made the state Moved/Freed).
           An Owned state has no provenance; NONE has none either. */
        return false;
    }
    *dst_state = ns;
    if (!dst_site)
        return true;
    if (ns == OS_NONE || ns == OS_OWNED) {
        *dst_site = SIR_NONE;
    } else if (old == OS_NONE) {
        *dst_site = in_site;
    } else if (old == OS_OWNED && (in_state == OS_MOVED || in_state == OS_FREED)) {
        *dst_site = in_site;
    } else if ((old == OS_MOVED || old == OS_FREED) && in_state == OS_OWNED) {
        /* The existing non-Owned predecessor supplies the provenance. */
    } else if (*dst_site == SIR_NONE) {
        *dst_site = in_site;
    }
    return true;
}

bool own_edge_inserts_drop(OwnState join_state, OwnState pred_out) {
    /* Q82: an Owned incoming edge into a Moved join gets a static drop. */
    return join_state == OS_MOVED && pred_out == OS_OWNED;
}

/* ---- loop provenance ---- */

static uint32_t join_max_succs(const SirBody *b) {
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

/* True when TO is reachable from FROM in the CFG (FROM == TO is true). */
static bool join_reachable(const SirBody *b, SirBlock from, SirBlock to) {
    uint8_t *seen;
    SirBlock *stack, *succ;
    uint32_t sp = 0, msucc, nb = b->nblocks;
    bool found = false;

    if (from >= nb || to >= nb)
        return false;
    if (from == to)
        return true;
    seen = (uint8_t *)base_calloc_n(nb, 1, "own loop reach");
    stack = (SirBlock *)base_calloc_n(nb, sizeof *stack, "own loop reach");
    msucc = join_max_succs(b);
    succ = (SirBlock *)base_calloc_n(msucc, sizeof *succ, "own loop reach");
    seen[from] = 1;
    stack[sp++] = from;
    while (sp && !found) {
        SirBlock u = stack[--sp];
        uint32_t ns = sir_succs(b, u, succ), i;

        for (i = 0; i < ns && i < msucc; i++) {
            SirBlock w = succ[i];

            if (w == to) {
                found = true;
                break;
            }
            if (w < nb && !seen[w]) {
                seen[w] = 1;
                stack[sp++] = w;
            }
        }
    }
    free(succ);
    free(stack);
    free(seen);
    return found;
}

static bool join_block_of_point(const SirBody *b, SirPt pt, SirBlock *out) {
    uint32_t i;

    if (!b || pt == SIR_NONE)
        return false;
    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];

        if (bd->first == SIR_NONE)
            continue;
        if (pt >= bd->first && pt - bd->first <= bd->nstmt) {
            if (out)
                *out = i;
            return true;
        }
    }
    return false;
}

bool own_loop_provenance(const OwnCx *oc, SirLocal local, SirPt site,
                         SirBlock *header) {
    const SirBody *b;
    SirBlock sb = SIR_NONE;
    uint32_t h;

    if (header)
        *header = SIR_NONE;
    if (!oc || !oc->b || !oc->own || !oc->own->entry || !oc->own->move_site)
        return false;
    b = oc->b;
    if (local >= b->nlocals || site == SIR_NONE)
        return false;
    if (!join_block_of_point(b, site, &sb))
        return false;
    for (h = 0; h < b->nblocks; h++) {
        size_t idx;

        if (!(b->blocks[h].flags & BF_LOOP_HEADER))
            continue;
        idx = (size_t)h * (size_t)b->nlocals + (size_t)local;
        if (oc->own->entry[idx] != OS_MOVED ||
            oc->own->move_site[idx] != site)
            continue;
        /* The move site must be in the natural loop of the header: the
           header reaches the site's block and that block reaches the header
           (the back edge). */
        if (join_reachable(b, h, sb) && join_reachable(b, sb, h)) {
            if (header)
                *header = h;
            return true;
        }
    }
    return false;
}
