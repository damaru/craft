/* M5c c22: location-insensitive region explanation
 * (spec/borrow-checker.md §10.5, §10.12 phase 3; compiler/docs/sir.md
 * "Region inference" item 9).
 *
 * `region_explain` explains why element ELEM is in the value of region VAR
 * after solving.  It walks the recorded outlives constraints backwards from
 * VAR: at each step it takes the first constraint in `RegionCx.cons` order
 * whose longer region is the current one and whose shorter region's value
 * already contains ELEM (and which has not been visited yet, so cycles end
 * cleanly).  The walk stops at a variable that carries ELEM without an
 * incoming constraint (a liveness seed or a universal seed), which is the
 * "first cause".  Notes are emitted at each constraint's source point with
 * the constraint reason, from the seed outwards, followed by a note naming
 * the seed point or lifetime.  The pass is deliberately location-
 * insensitive: it reads the final `val` table and `cons`, not solver
 * iteration state. */

#include <stdlib.h>
#include <string.h>

#include "region.h"
#include "diag.h"
#include "intern.h"
#include "sig.h"
#include "sir/sir.h"

/* Position of the statement or terminator at PT, falling back to the body
 * position. */
static Pos point_pos(const SirBody *b, SirPt pt) {
    uint32_t blk;

    if (!b)
        return (Pos){ 0, 0 };
    if (pt == SIR_NONE)
        return b->pos;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (pt < bd->first)
            continue;
        if (pt - bd->first < bd->nstmt)
            return bd->stmt[pt - bd->first].org.pos;
        if (pt - bd->first == bd->nstmt)
            return bd->term.org.pos;
    }
    return b->pos;
}

static const char *reason_text(uint8_t reason) {
    switch (reason) {
    case RS_ASSIGN:
        return "the region flows through this assignment";
    case RS_CALL:
        return "the region flows into this call";
    case RS_RETURN:
        return "the region flows to the return value";
    case RS_STORE:
        return "the region flows through this store";
    case RS_CAPTURE:
        return "the region flows into this closure capture";
    case RS_LIVE:
        return "the value is live here";
    case RS_BOUND:
        return "this lifetime bound is declared here";
    default:
        return "the region flows here";
    }
}

static const char *life_name(const RegionCx *rcx, RVar var) {
    const SirSig *sig = rcx && rcx->body ? rcx->body->sig : NULL;
    const char *s;

    if (!sig || !sig->life_name || var == 0 || var > rcx->nuniv ||
        var - 1u >= sig->nlife)
        return NULL;
    s = intern_str_any(sig->life_name[var - 1u]);
    return s && s[0] ? s : NULL;
}

/* Local index whose slot variable range contains VAR, or SIR_NONE. */
static SirLocal var_local(const RegionCx *rcx, RVar var) {
    const SirBody *b = rcx ? rcx->body : NULL;
    uint32_t l;

    if (!b || !rcx->local_var0 || !rcx->local_nslots)
        return SIR_NONE;
    for (l = 0; l < b->nlocals; l++) {
        uint64_t base = rcx->local_var0[l];
        uint64_t end = base + rcx->local_nslots[l];

        if (var >= base && var < end)
            return l;
    }
    return SIR_NONE;
}

static void note_seed(const RegionCx *rcx, RVar var, uint32_t elem,
                      DiagId id, Diags *diags) {
    const SirBody *b = rcx->body;
    bool is_point = b && elem < b->npoints;
    Pos at = is_point ? point_pos(b, elem) : (b ? b->pos : (Pos){ 0, 0 });

    if (var == 0) {
        diag_note(diags, id, at,
                  "the `static` lifetime contains this element (region r0)");
        return;
    }
    if (var <= rcx->nuniv) {
        const char *ln = life_name(rcx, var);

        if (is_point) {
            if (ln)
                diag_note(diags, id, at,
                          "lifetime `%s` contains this point (region r%u)",
                          ln, var);
            else
                diag_note(diags, id, at,
                          "universal region r%u contains this point", var);
            return;
        }
        if (b && elem - b->npoints < rcx->nuniv) {
            RVar ev = elem - b->npoints + 1u;
            const char *en = life_name(rcx, ev);

            if (ev == var) {
                if (ln)
                    diag_note(diags, id, at,
                              "lifetime `%s` ends here (region r%u)", ln, var);
                else
                    diag_note(diags, id, at,
                              "universal region r%u ends here", var);
            } else if (ln && en) {
                diag_note(diags, id, at,
                          "lifetime `%s` outlives lifetime `%s` (regions r%u, r%u)",
                          ln, en, var, ev);
            } else {
                diag_note(diags, id, at,
                          "region r%u outlives region r%u at the end of the body",
                          var, ev);
            }
            return;
        }
    }
    {
        SirLocal local = var_local(rcx, var);
        const char *nm = NULL;

        if (local != SIR_NONE && b && local < b->nlocals) {
            nm = intern_str_any(b->locals[local].name);
            if (nm && !nm[0])
                nm = NULL;
        }
        if (nm && is_point)
            diag_note(diags, id, at,
                      "value of `%s` is live here (region r%u)", nm, var);
        else if (is_point)
            diag_note(diags, id, at,
                      "the value is live here (region r%u)", var);
        else
            diag_note(diags, id, at,
                      "region r%u contains this element", var);
    }
}

void region_explain(const RegionCx *rcx, RVar var, uint32_t elem, DiagId id,
                    Diags *diags) {
    const SirBody *b;
    Outlives *steps = NULL;
    uint8_t *visited = NULL;
    uint32_t nsteps = 0, cur, i;
    bool found;

    if (!rcx || !rcx->body || !diags || id == DIAG_NONE)
        return;
    b = rcx->body;
    if (!rcx->val || var >= rcx->nvars || elem >= rcx->nelem)
        return;
    if (!rcx->val[var].w || !bits_test(&rcx->val[var], elem))
        return;

    steps = (Outlives *)xcalloc(rcx->nvars ? rcx->nvars : 1u, sizeof *steps);
    visited = (uint8_t *)xcalloc(rcx->nvars ? rcx->nvars : 1u, 1);
    cur = var;
    for (;;) {
        visited[cur] = 1;
        found = false;
        if (rcx->cons.v) {
            for (i = 0; i < rcx->cons.n; i++) {
                const Outlives *c = &rcx->cons.v[i];

                if (c->longer != cur || c->shorter == cur ||
                    c->shorter >= rcx->nvars || visited[c->shorter] ||
                    !rcx->val[c->shorter].w ||
                    !bits_test(&rcx->val[c->shorter], elem))
                    continue;
                steps[nsteps++] = *c;
                cur = c->shorter;
                found = true;
                break;
            }
        }
        if (!found || nsteps >= rcx->nvars)
            break;
    }

    note_seed(rcx, cur, elem, id, diags);
    for (i = nsteps; i > 0; i--) {
        const Outlives *c = &steps[i - 1u];
        Pos at = point_pos(b, c->at);

        diag_note(diags, id, at, "region r%u contains r%u: %s",
                  c->longer, c->shorter, reason_text(c->reason));
    }
    free(visited);
    free(steps);
    (void)b;
}
