/* M5c c21: loans in scope (spec/borrow-checker.md §10.4, §10.5,
 * §10.12 phase 4; compiler/docs/sir.md "Region inference" item 7).
 *
 * `loanflow_compute` does two things, both from the final numbering:
 *
 *   1. It fills `SirLoanInfo.reserve` and `SirLoanInfo.activate`: a loan is
 *      reserved at the `RV_REF` statement that creates it; a two-phase loan
 *      is activated at the `TM_CALL` terminator that lists it in
 *      `activate[]`.  A loan active where it is formed has both points at its
 *      creation point.
 *   2. It runs a forward dataflow over loan bitsets (`LoanFlow`):
 *
 *        - a loan is generated into the block state after its `RV_REF`
 *          statement; a two-phase loan is active only after its activation
 *          call, an immediate loan is active as soon as it is in scope;
 *        - a loan survives to a point only if the point is in the loan's
 *          region value and on a path from creation that stays inside the
 *          region; the region is the slot-0 variable of the destination
 *          local of the creating `RV_REF` (`RegionCx` has no per-loan map;
 *          `regions_alloc` lays out `local_var0[local] + slot`);
 *        - an assignment whose destination is a deref-bearing prefix of the
 *          loan's place kills the loan (and its activation).
 *
 *   `in_scope_entry[b]` / `active_entry[b]` are the states at block entry,
 *   already filtered to the block's first point (the state before that point
 *   executes).  Every block has a terminator point, so this is the standard
 *   block-entry state.  The state after a terminator activation is
 *   propagated to successors and filtered there.
 *
 * `loan_in_scope` replays only the queried loan from the block entry to the
 * point (headers and loop back-edges need no special case: the fixed point
 * already accounts for them). */

#include <stdlib.h>
#include <string.h>

#include "region.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "sir/tyview.h"

/* ---- place and loan helpers ---- */

static bool place_present(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->id == SIR_NONE)
        return false;
    if (p->base == PB_LOCAL)
        return p->id < b->nlocals;
    if (p->base == PB_GLOBAL)
        return p->id < b->nglobals;
    return false;
}

static bool loan_is_two_phase(const SirLoanInfo *li) {
    return li && (li->kind == SB_MUT_2PHASE || li->two_phase != 0);
}

static bool proj_same(const SirProj *a, const SirProj *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case PJ_FIELD:
    case PJ_DOWNCAST:
        return a->idx == b->idx;
    case PJ_INDEX:
        if (a->key == SIR_NONE && b->key == SIR_NONE)
            return a->idx == b->idx;
        return true;
    case PJ_DEREF:
        return true;
    default:
        return a->idx == b->idx;
    }
}

/* True when DST is a prefix of LP and that prefix goes through a PJ_DEREF
 * projection (the loan-kill rule). */
static bool place_is_deref_prefix(const SirPlace *lp, const SirPlace *dst) {
    uint32_t nd, nl, i;
    bool deref = false;

    if (!lp || !dst || lp->base != dst->base || lp->id != dst->id)
        return false;
    nd = dst->proj ? dst->nproj : 0;
    nl = lp->proj ? lp->nproj : 0;
    if (nd > nl)
        return false;
    for (i = 0; i < nd; i++) {
        if (!proj_same(&dst->proj[i], &lp->proj[i]))
            return false;
        if (dst->proj[i].kind == PJ_DEREF)
            deref = true;
    }
    return deref;
}

/* ---- region value helper ---- */

/* True when PT is in the region LV.  With no region table (or an unknown
 * loan variable) the loan is treated as live at every point. */
static bool region_has(const RegionCx *rcx, RVar lv, SirPt pt) {
    const Bits *b;

    if (!rcx || !rcx->val || rcx->nvars == 0 || rcx->nelem == 0)
        return true;
    if (lv == SIR_NONE || lv >= rcx->nvars)
        return true;
    b = &rcx->val[lv];
    if (!b->w || b->n == 0)
        return true;
    if (pt >= b->n)
        return false;
    return bits_test(b, pt);
}

/* Slot-0 region variable of LOCAL (the destination region of a borrow
 * assigned to it). */
static RVar slot0_var(const RegionCx *rcx, SirLocal local) {
    const SirBody *b = rcx ? rcx->body : NULL;

    if (!b || local >= b->nlocals || !rcx->local_var0 ||
        !rcx->local_nslots || rcx->local_nslots[local] == 0)
        return SIR_NONE;
    if (b->tv && b->tv->slots) {
        SirSlot sl;
        uint32_t n = b->tv->slots(b->tv->cx, b->locals[local].ty, &sl, 1);

        if (n > 0) {
            if (sl.kind == (uint8_t)SRK_STATIC)
                return 0;
            if (sl.kind == (uint8_t)SRK_PARAM && sl.id < rcx->nuniv)
                return sl.id + 1u;
        }
    }
    return rcx->local_var0[local];
}

/* Region variable of the loan created by a destination place. */
static RVar dst_place_var(const RegionCx *rcx, const SirPlace *dst) {
    if (!rcx || !rcx->body || !dst || dst->base != PB_LOCAL ||
        dst->id == SIR_NONE || dst->id >= rcx->body->nlocals)
        return SIR_NONE;
    return slot0_var(rcx, dst->id);
}

/* Find the region variable of LOAN by its creating RV_REF statement. */
static RVar loan_region_var(const RegionCx *rcx, SirLoan loan) {
    const SirBody *b = rcx ? rcx->body : NULL;
    uint32_t blk;

    if (!b || loan >= b->nloans)
        return SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind == RV_REF && rv->loan == loan)
                return dst_place_var(rcx, &s->u.assign.dst);
        }
    }
    return SIR_NONE;
}

/* ---- point and block lookup ---- */

static bool find_point(const SirBody *b, SirPt pt, SirBlock *out_blk,
                       uint32_t *out_idx) {
    uint32_t blk;

    if (!b || !out_blk || !out_idx)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (pt < bd->first)
            continue;
        if (pt - bd->first <= bd->nstmt) {
            *out_blk = blk;
            *out_idx = pt - bd->first;
            return true;
        }
    }
    return false;
}

static SirPt block_first(const SirBody *b, SirBlock blk) {
    if (!b || blk >= b->nblocks)
        return SIR_NONE;
    return b->blocks[blk].first;
}

/* ---- loan point scan and region map ---- */

static void compute_loan_points(SirBody *b) {
    uint32_t blk, l;

    if (!b)
        return;
    for (l = 0; l < b->nloans; l++) {
        b->loans[l].reserve = SIR_NONE;
        b->loans[l].activate = SIR_NONE;
    }
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != RV_REF || rv->loan == SIR_NONE ||
                rv->loan >= b->nloans)
                continue;
            if (b->loans[rv->loan].reserve == SIR_NONE)
                b->loans[rv->loan].reserve = bd->first + si;
            if (!loan_is_two_phase(&b->loans[rv->loan]) &&
                b->loans[rv->loan].activate == SIR_NONE)
                b->loans[rv->loan].activate = bd->first + si;
        }
        if (bd->term.kind == TM_CALL) {
            uint32_t i;

            for (i = 0; i < bd->term.u.call.nact; i++) {
                SirLoan l2 = bd->term.u.call.act ? bd->term.u.call.act[i]
                                                 : SIR_NONE;

                if (l2 == SIR_NONE || l2 >= b->nloans)
                    continue;
                if (loan_is_two_phase(&b->loans[l2]) &&
                    b->loans[l2].activate == SIR_NONE)
                    b->loans[l2].activate = bd->first + bd->nstmt;
            }
        }
    }
}

/* Build the loan -> destination slot-0 variable table.  Caller frees the
 * returned array (one RVar per loan). */
static RVar *build_lvar(const RegionCx *rcx) {
    const SirBody *b = rcx ? rcx->body : NULL;
    RVar *lvar;
    uint32_t l, blk;

    if (!b || b->nloans == 0)
        return NULL;
    lvar = (RVar *)xmalloc((size_t)b->nloans * sizeof *lvar);
    for (l = 0; l < b->nloans; l++)
        lvar[l] = SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != RV_REF || rv->loan == SIR_NONE ||
                rv->loan >= b->nloans || lvar[rv->loan] != SIR_NONE)
                continue;
            lvar[rv->loan] = dst_place_var(rcx, &s->u.assign.dst);
        }
    }
    return lvar;
}

/* ---- transfer ---- */

static void kill_loans(const SirBody *b, Bits *live, Bits *active,
                       const SirPlace *dst) {
    uint32_t l;

    if (!b || !live || !dst || !place_present(b, dst))
        return;
    for (l = bits_next(live, 0); l < live->n; l = bits_next(live, l + 1)) {
        if (l < b->nloans && place_is_deref_prefix(&b->loans[l].place, dst)) {
            bits_clear(live, l);
            if (active)
                bits_clear(active, l);
        }
    }
}

static void stmt_loans(const SirBody *b, const SirStmt *s, Bits *live,
                       Bits *active) {
    const SirRvalue *rv;

    if (!b || !s || s->kind != ST_ASSIGN)
        return;
    rv = &s->u.assign.rv;
    if (rv->kind == RV_REF && rv->loan != SIR_NONE && rv->loan < b->nloans) {
        bits_set(live, rv->loan);
        if (!loan_is_two_phase(&b->loans[rv->loan]))
            bits_set(active, rv->loan);
    }
    kill_loans(b, live, active, &s->u.assign.dst);
}

static void term_loans(const SirBody *b, const SirTerm *t, Bits *live,
                       Bits *active) {
    uint32_t i;

    if (!b || !t || t->kind != TM_CALL)
        return;
    for (i = 0; i < t->u.call.nact; i++) {
        SirLoan l = t->u.call.act ? t->u.call.act[i] : SIR_NONE;

        if (l == SIR_NONE || l >= b->nloans)
            continue;
        if (bits_test(live, l))
            bits_set(active, l);
    }
}

static void filter_point(const RegionCx *rcx, const RVar *lvar, Bits *live,
                         Bits *active, SirPt pt) {
    uint32_t l;

    if (!rcx || !rcx->val || rcx->nvars == 0 || rcx->nelem == 0)
        return;
    for (l = bits_next(live, 0); l < live->n; l = bits_next(live, l + 1)) {
        RVar lv = lvar ? lvar[l] : SIR_NONE;

        if (region_has(rcx, lv, pt))
            continue;
        bits_clear(live, l);
        if (active)
            bits_clear(active, l);
    }
}

static void block_transfer(const RegionCx *rcx, const RVar *lvar,
                           SirBlock blk, const Bits *in_scope,
                           const Bits *in_active, Bits *out_scope,
                           Bits *out_active, Bits *live, Bits *active) {
    const SirBody *b = rcx->body;
    const SirBlockData *bd = &b->blocks[blk];
    uint32_t si;

    bits_copy(live, in_scope);
    bits_copy(active, in_active);
    for (si = 0; si < bd->nstmt; si++) {
        stmt_loans(b, &bd->stmt[si], live, active);
        filter_point(rcx, lvar, live, active, bd->first + si + 1u);
    }
    term_loans(b, &bd->term, live, active);
    bits_copy(out_scope, live);
    bits_copy(out_active, active);
}

/* ---- public: loan flow ---- */

static void alloc_flow(const RegionCx *rcx, LoanFlow *lf, uint32_t nblocks,
                       uint32_t nloans) {
    Arena *ar = rcx->body ? rcx->body->arena : NULL;
    Bits *ins, *act;
    uint32_t i;

    if (!ar || !lf)
        return;
    ins = (Bits *)arena_alloc(ar, (size_t)(nblocks ? nblocks : 1u) * sizeof *ins);
    act = (Bits *)arena_alloc(ar, (size_t)(nblocks ? nblocks : 1u) * sizeof *act);
    if (!ins || !act)
        return;
    for (i = 0; i < nblocks; i++) {
        Bits *a = bits_new(ar, nloans);
        Bits *c = bits_new(ar, nloans);

        ins[i] = *a;
        act[i] = *c;
    }
    lf->in_scope_entry = ins;
    lf->active_entry = act;
}

void loanflow_compute(const RegionCx *rcx, LoanFlow *lf) {
    SirBody *b;
    RVar *lvar = NULL;
    Arena *sa = NULL;
    Bits *out_scope = NULL, *out_active = NULL, *live = NULL, *active = NULL;
    Bits *cand_scope = NULL, *cand_active = NULL;
    uint32_t *queue = NULL;
    uint8_t *inq = NULL, *seen = NULL;
    uint32_t nblocks, nloans, qcap, head = 0, tail = 0, qcount = 0, msucc, i;
    SirBlock *succ = NULL;
    SirBlock entry;

    if (!rcx || !rcx->body || !lf)
        return;
    lf->regions = rcx;
    b = rcx->body;
    nblocks = b->nblocks;
    nloans = b->nloans;

    compute_loan_points(b);
    alloc_flow(rcx, lf, nblocks, nloans);
    if (!lf->in_scope_entry || !lf->active_entry)
        return;
    if (nblocks == 0 || nloans == 0)
        return;
    entry = b->entry;
    if (entry >= nblocks)
        return;

    lvar = build_lvar(rcx);
    sa = arena_new();
    if (!sa) {
        free(lvar);
        return;
    }
    out_scope = bits_new(sa, nloans);
    out_active = bits_new(sa, nloans);
    live = bits_new(sa, nloans);
    active = bits_new(sa, nloans);
    cand_scope = bits_new(sa, nloans);
    cand_active = bits_new(sa, nloans);

    msucc = 1;
    for (i = 0; i < nblocks; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t->kind == TM_SWITCH) {
            uint32_t n = t->u.sw.ncase + 1u;

            if (t->u.sw.otherwise != SIR_NONE)
                n++;
            if (n > msucc)
                msucc = n;
        }
    }
    succ = (SirBlock *)base_calloc_n(msucc, sizeof *succ, "loan flow succs");
    qcap = nblocks + 1u;
    queue = (uint32_t *)base_calloc_n(qcap, sizeof *queue, "loan flow queue");
    inq = (uint8_t *)base_calloc_n(nblocks, 1, "loan flow queue flags");
    seen = (uint8_t *)base_calloc_n(nblocks, 1, "loan flow seen flags");

    seen[entry] = 1;
    queue[tail++] = entry;
    if (tail == qcap)
        tail = 0;
    inq[entry] = 1;
    qcount = 1;

    while (qcount > 0) {
        SirBlock blk = queue[head];
        uint32_t ns, j;

        head++;
        if (head == qcap)
            head = 0;
        qcount--;
        inq[blk] = 0;

        block_transfer(rcx, lvar, blk, &lf->in_scope_entry[blk],
                       &lf->active_entry[blk], out_scope, out_active, live,
                       active);
        ns = sir_succs(b, blk, succ);
        for (j = 0; j < ns && j < msucc; j++) {
            SirBlock to = succ[j];
            bool ch = false;
            SirPt first;

            if (to >= nblocks)
                continue;
            bits_copy(cand_scope, out_scope);
            bits_copy(cand_active, out_active);
            first = block_first(b, to);
            if (first != SIR_NONE)
                filter_point(rcx, lvar, cand_scope, cand_active, first);
            if (bits_or(&lf->in_scope_entry[to], cand_scope))
                ch = true;
            if (bits_or(&lf->active_entry[to], cand_active))
                ch = true;
            if (!seen[to]) {
                seen[to] = 1;
                if (!inq[to]) {
                    queue[tail++] = to;
                    if (tail == qcap)
                        tail = 0;
                    inq[to] = 1;
                    qcount++;
                }
            } else if (ch && !inq[to]) {
                queue[tail++] = to;
                if (tail == qcap)
                    tail = 0;
                inq[to] = 1;
                qcount++;
            }
        }
    }

    arena_free(sa);
    free(seen);
    free(inq);
    free(queue);
    free(succ);
    free(lvar);
}

/* ---- public: query ---- */

bool loan_in_scope(const RegionCx *rcx, const LoanFlow *lf, SirLoan loan,
                   SirPt pt) {
    const SirBody *b;
    SirBlock blk = SIR_NONE;
    uint32_t idx = 0, i;
    RVar lv;
    bool live;

    if (!rcx || !rcx->body || !lf || !lf->in_scope_entry)
        return false;
    b = rcx->body;
    if (loan >= b->nloans || !find_point(b, pt, &blk, &idx) ||
        blk >= b->nblocks || !lf->in_scope_entry[blk].w)
        return false;
    lv = loan_region_var(rcx, loan);
    live = bits_test(&lf->in_scope_entry[blk], loan);
    /* The block entry is already the state before its first point; replay
     * the statements that precede IDX, applying the same transfer and the
     * region filter at each point. */
    for (i = 0; i < idx && i < b->blocks[blk].nstmt; i++) {
        const SirStmt *s = &b->blocks[blk].stmt[i];
        const SirRvalue *rv;

        if (s->kind == ST_ASSIGN) {
            rv = &s->u.assign.rv;
            if (rv->kind == RV_REF && rv->loan == loan)
                live = true;
            if (place_present(b, &s->u.assign.dst) &&
                place_is_deref_prefix(&b->loans[loan].place,
                                      &s->u.assign.dst))
                live = false;
        }
        if (live && !region_has(rcx, lv, b->blocks[blk].first + i + 1u))
            live = false;
    }
    return live;
}
