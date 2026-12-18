/* M5e e21: body-facts state and loan replay
 * (spec/borrow-checker.md §10.12 phase 6, SI-097; compiler/docs/sir.md
 * "--dump-facts").
 *
 * `facts_build` (facts.c) scans the events and calls `facts_state_attach`:
 *
 *   - `state_entry` copies the ownership dataflow's block-entry `OwnState`
 *     table (`OwnInfo`); a missing table is zeroed (`OS_NONE`), matching
 *     `facts_build(NULL, body, NULL, NULL)`;
 *   - `loan_entry` copies the loan flow's block-entry in-scope bitset
 *     (`LoanFlow.in_scope_entry`), or an empty bitset per block;
 *   - when the loan flow carries its solved `RegionCx`, an arena copy of it
 *     and each loan's slot-0 region variable are kept so replay applies the
 *     same per-point solved-region filter as `loanscope.c`;
 *   - `loop_roots` holds, for every `BF_LOOP_HEADER` block, the roots
 *     assigned or `Mut`-loaned anywhere in the natural loop of its back
 *     edges (C.3a loop-entry invalidation).
 *
 * `facts_state`, `facts_loan_live` and `facts_loop_invalidated` are the
 * public queries.  Both replays start from the block entry and walk the
 * block's statements to the queried point, so no per-point state or loan
 * bitsets are stored.
 *
 * Ownership replay mirrors `moves_xfer.c`'s statement transfers: a
 * whole-local assignment sets `Owned`, a moved operand sets `Moved` (`SO_MOVE`
 * anywhere, and non-`Copy` `SO_COPY` operands of `RV_CLOSURE`/`RV_BOX` which
 * force a move), `ST_FREE` and `DROP_EXPLICIT` set `Freed`, and `ST_CONSUME`
 * sets `Moved`; scope/temp/overwrite/inserted/unbound drops leave the lattice
 * unchanged because elaboration decides which are real.
 *
 * Loan replay creates a loan at its `RV_REF` statement, kills a loan whose
 * place passes through a `PJ_DEREF` prefix of an assignment destination, and
 * (when the solved region table is attached) drops any loan whose region does
 * not contain the next point, exactly like `loanflow_compute`'s block
 * transfer. */

#include <stdlib.h>
#include <string.h>

#include "facts_int.h"

#include "check.h"
#include "own.h"
#include "regvars.h"
#include "region.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "sir/tyview.h"

/* ---- small place and loan predicates ---- */

static bool place_present(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->id == SIR_NONE)
        return false;
    if (p->base == PB_LOCAL)
        return p->id < b->nlocals;
    if (p->base == PB_GLOBAL)
        return p->id < b->nglobals;
    return false;
}

static bool place_is_whole_local(const SirPlace *p, SirLocal local) {
    return p && p->base == PB_LOCAL && p->id == local &&
           (p->proj == NULL || p->nproj == 0);
}

/* Root local of a place, or SIR_NONE for a global (or an absent) root. */
static SirLocal place_root_local(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->base != PB_LOCAL || p->id == SIR_NONE ||
        p->id >= b->nlocals)
        return SIR_NONE;
    return p->id;
}

static bool loan_is_mut(const SirLoanInfo *li) {
    return li && (li->kind == SB_MUT || li->kind == SB_MUT_2PHASE);
}

/* Two projections agree the way place_overlaps treats them: a run-time
 * index agrees with anything, a constant index only with the same value. */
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
 * projection (the loan-kill rule of the loan flow). */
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

static bool local_is_copy(const SirBody *b, SirLocal local) {
    const TyView *tv = b ? b->tv : NULL;

    if (!tv || !tv->is_copy || local >= b->nlocals || !b->locals)
        return false;
    return tv->is_copy(tv->cx, b->locals[local].ty);
}

/* ---- ownership replay ---- */

static bool rv_moves_local(const SirBody *b, const SirRvalue *rv,
                           SirLocal local) {
    uint32_t i;

    if (!rv || !rv->ops)
        return false;
    for (i = 0; i < rv->n; i++) {
        const SirOperand *op = &rv->ops[i];

        if (op->kind == SO_CONST || (op->flags & SOF_REBORROW))
            continue;
        if (!place_is_whole_local(&op->place, local))
            continue;
        if (op->kind == SO_MOVE)
            return true;
        /* `RV_CLOSURE` and `RV_BOX` force a move of a non-Copy `SO_COPY`
         * operand (`moves_xfer.c`). */
        if ((rv->kind == RV_CLOSURE || rv->kind == RV_BOX) &&
            op->kind == SO_COPY && !local_is_copy(b, local))
            return true;
    }
    return false;
}

static OwnState xfer_state(const SirBody *b, OwnState st, SirLocal local,
                           const SirStmt *s) {
    switch (s->kind) {
    case ST_ASSIGN:
        if (place_is_whole_local(&s->u.assign.dst, local))
            return OS_OWNED;
        if (rv_moves_local(b, &s->u.assign.rv, local))
            return OS_MOVED;
        return st;
    case ST_FREE:
        if (place_is_whole_local(&s->u.place, local))
            return OS_FREED;
        return st;
    case ST_DROP:
        if (s->u.drop.dk == DROP_EXPLICIT &&
            place_is_whole_local(&s->u.drop.place, local))
            return OS_FREED;
        return st;
    case ST_CONSUME:
        if (place_root_local(b, &s->u.place) == local)
            return OS_MOVED;
        return st;
    default:
        return st;
    }
}

/* ---- loan replay ---- */

static void kill_loans(const SirBody *b, Bits *live, const SirPlace *dst) {
    uint32_t l;

    if (!b || !live || !dst)
        return;
    for (l = bits_next(live, 0); l < live->n; l = bits_next(live, l + 1)) {
        if (l < b->nloans && place_is_deref_prefix(&b->loans[l].place, dst))
            bits_clear(live, l);
    }
}

static void xfer_loans(const SirBody *b, Bits *live, const SirStmt *s) {
    if (!s || s->kind != ST_ASSIGN)
        return;
    if (s->u.assign.rv.kind == RV_REF &&
        s->u.assign.rv.loan != SIR_NONE &&
        s->u.assign.rv.loan < b->nloans)
        bits_set(live, s->u.assign.rv.loan);
    kill_loans(b, live, &s->u.assign.dst);
}

/* Same region-value test as loanscope.c: no table (or an unknown loan
 * variable) means the loan is live at every point. */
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

static void filter_loans(const BodyFacts *f, Bits *live, SirPt pt) {
    uint32_t l;

    if (!f || !f->regions || !f->loan_var || !live)
        return;
    for (l = bits_next(live, 0); l < live->n; l = bits_next(live, l + 1)) {
        RVar lv = l < f->nloans ? f->loan_var[l] : SIR_NONE;

        if (!region_has(f->regions, lv, pt))
            bits_clear(live, l);
    }
}

/* ---- point to block lookup ---- */

static bool find_block(const SirBody *b, SirPt pt, SirBlock *out_blk,
                       uint32_t *out_idx) {
    uint32_t lo, hi, blk;
    const SirBlockData *bd;

    if (!b || pt >= b->npoints || b->nblocks == 0)
        return false;
    /* Block `first` values are strictly increasing (sir_number). */
    lo = 0;
    hi = b->nblocks;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2u;

        if (b->blocks[mid].first <= pt)
            lo = mid + 1u;
        else
            hi = mid;
    }
    if (lo == 0)
        return false;
    blk = lo - 1u;
    bd = &b->blocks[blk];
    if (pt < bd->first || pt - bd->first > bd->nstmt)
        return false;
    if (out_blk)
        *out_blk = blk;
    if (out_idx)
        *out_idx = pt - bd->first;
    return true;
}

/* ---- loop invalidation roots ---- */

/* Collect the roots assigned or Mut-loaned by one statement (or terminator
 * when TERM is true) into ROOTS. */
static void collect_inval_stmt(const SirBody *b, const SirStmt *st, Bits *roots) {
    const SirRvalue *rv;

    switch (st->kind) {
    case ST_ASSIGN: {
        SirLocal r = place_root_local(b, &st->u.assign.dst);

        if (r != SIR_NONE)
            bits_set(roots, r);
        rv = &st->u.assign.rv;
        if (rv->kind == RV_REF && rv->loan != SIR_NONE &&
            rv->loan < b->nloans) {
            const SirLoanInfo *li = &b->loans[rv->loan];

            if (loan_is_mut(li)) {
                SirLocal lr = place_root_local(b, &rv->place);

                if (lr != SIR_NONE)
                    bits_set(roots, lr);
            }
        }
        break;
    }
    default:
        break;
    }
}

static void collect_inval_term(const SirBody *b, const SirTerm *t, Bits *roots) {
    uint32_t i;

    if (t->kind != TM_CALL)
        return;
    if (place_present(b, &t->u.call.dest)) {
        SirLocal r = place_root_local(b, &t->u.call.dest);

        if (r != SIR_NONE)
            bits_set(roots, r);
    }
    for (i = 0; i < t->u.call.nact; i++) {
        SirLoan l = t->u.call.act ? t->u.call.act[i] : SIR_NONE;

        if (l == SIR_NONE || l >= b->nloans)
            continue;
        if (loan_is_mut(&b->loans[l])) {
            SirLocal lr = place_root_local(b, &b->loans[l].place);

            if (lr != SIR_NONE)
                bits_set(roots, lr);
        }
    }
}

static uint32_t max_succs(const SirBody *b) {
    uint32_t i, m = 2;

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

/* Natural loop of the back edges into HEADER, or NULL when HEADER has none. */
static Bits *compute_loop_roots(Arena *ar, const SirBody *b, SirBlock header) {
    uint32_t nb = b->nblocks, i;
    uint8_t *inloop = NULL, *reach = NULL;
    SirBlock *stack = NULL;
    uint32_t *pfirst = NULL;
    SirBlock *plist = NULL;
    uint32_t msucc;
    SirBlock *succ = NULL;
    Bits *roots;
    bool any = false;

    if (header >= nb)
        return NULL;
    roots = bits_new(ar, b->nlocals);
    inloop = (uint8_t *)arena_alloc(ar, nb);
    reach = (uint8_t *)arena_alloc(ar, nb);
    stack = (SirBlock *)arena_alloc(ar, (size_t)nb * sizeof *stack);
    msucc = max_succs(b);
    succ = (SirBlock *)arena_alloc(ar, (size_t)msucc * sizeof *succ);

    /* Nodes reachable from the header. */
    {
        uint32_t sp = 0;

        reach[header] = 1;
        stack[sp++] = header;
        while (sp) {
            SirBlock u = stack[--sp];
            uint32_t ns = sir_succs(b, u, succ), j;

            for (j = 0; j < ns && j < msucc; j++) {
                if (succ[j] != SIR_NONE && succ[j] < nb && !reach[succ[j]]) {
                    reach[succ[j]] = 1;
                    stack[sp++] = succ[j];
                }
            }
        }
    }

    sir_preds(b, &pfirst, &plist);
    if (!pfirst)
        return roots;
    for (i = pfirst[header]; i < pfirst[header + 1u]; i++) {
        SirBlock u = plist[i];

        if (u >= nb)
            continue;
        if (u != header && !reach[u])
            continue;               /* not a back edge */
        any = true;
        /* Reverse reachability from u without passing through the header. */
        {
            uint32_t sp = 0;

            if (!inloop[u]) {
                inloop[u] = 1;
                stack[sp++] = u;
            }
            while (sp) {
                SirBlock w = stack[--sp];
                uint32_t k;

                for (k = pfirst[w]; k < pfirst[w + 1u]; k++) {
                    SirBlock p = plist[k];

                    if (p == header || p >= nb || inloop[p])
                        continue;
                    inloop[p] = 1;
                    stack[sp++] = p;
                }
            }
        }
    }
    if (!any)
        return roots;
    inloop[header] = 1;

    for (i = 0; i < nb; i++) {
        const SirBlockData *bd;
        uint32_t j;

        if (!inloop[i])
            continue;
        bd = &b->blocks[i];
        for (j = 0; j < bd->nstmt; j++)
            collect_inval_stmt(b, &bd->stmt[j], roots);
        collect_inval_term(b, &bd->term, roots);
    }
    return roots;
}

/* ---- attach ---- */

static void build_loan_vars(BodyFacts *f, Arena *ar) {
    uint32_t blk, l;

    f->loan_var = NULL;
    if (!f || !ar || !f->nloans)
        return;
    f->loan_var = (RVar *)arena_alloc(ar, (size_t)f->nloans * sizeof *f->loan_var);
    if (!f->loan_var)
        return;
    for (l = 0; l < f->nloans; l++)
        f->loan_var[l] = SIR_NONE;
    for (blk = 0; blk < f->nblocks; blk++) {
        const SirBlockData *bd = &f->body->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != RV_REF || rv->loan == SIR_NONE ||
                rv->loan >= f->nloans || f->loan_var[rv->loan] != SIR_NONE)
                continue;
            if (s->u.assign.dst.base == PB_LOCAL &&
                s->u.assign.dst.id != SIR_NONE &&
                s->u.assign.dst.id < f->body->nlocals)
                f->loan_var[rv->loan] =
                    regions_slot_var(f->regions, s->u.assign.dst.id, 0);
        }
    }
}

void facts_state_attach(BodyFacts *f, Arena *ar, const OwnInfo *own,
                        const LoanFlow *lf) {
    size_t nstate;
    uint32_t blk, nb;

    if (!f || !ar)
        return;
    nb = f->nblocks ? f->nblocks : 1u;

    /* Block-entry ownership states. */
    if (f->nlocals && f->nblocks > SIZE_MAX / f->nlocals)
        base_alloc_too_large("body facts state table");
    nstate = (size_t)f->nblocks * (size_t)f->nlocals;
    if (nstate > SIZE_MAX / sizeof *f->state_entry)
        base_alloc_too_large("body facts state table");
    f->state_entry = nstate
        ? (OwnState *)arena_alloc(ar, nstate * sizeof *f->state_entry)
        : NULL;
    if (nstate) {
        memset(f->state_entry, 0, nstate * sizeof *f->state_entry);
        if (own && own->entry)
            memcpy(f->state_entry, own->entry,
                   nstate * sizeof *f->state_entry);
    }

    /* Block-entry in-scope loan sets. */
    f->loan_entry = (Bits **)arena_alloc(ar, (size_t)nb * sizeof *f->loan_entry);
    for (blk = 0; blk < f->nblocks; blk++) {
        Bits *bb = bits_new(ar, f->nloans);

        if (lf && lf->in_scope_entry && lf->in_scope_entry[blk].w)
            bits_copy(bb, &lf->in_scope_entry[blk]);
        f->loan_entry[blk] = bb;
    }

    /* Solved region table (when the loan flow carries one): copied into the
     * body arena so queries remain valid after the region pass returns. */
    if (lf && lf->regions) {
        RegionCx *rc = (RegionCx *)arena_alloc(ar, sizeof *rc);

        if (rc) {
            *rc = *lf->regions;
            f->regions = rc;
            build_loan_vars(f, ar);
        }
    }

    /* Loop-entry invalidation roots per loop header. */
    f->loop_roots = (Bits **)arena_alloc(ar, (size_t)nb * sizeof *f->loop_roots);
    for (blk = 0; blk < nb; blk++)
        f->loop_roots[blk] = NULL;
    for (blk = 0; blk < f->nblocks; blk++) {
        if (f->body->blocks[blk].flags & BF_LOOP_HEADER)
            f->loop_roots[blk] = compute_loop_roots(ar, f->body, blk);
    }
}

/* ---- accessors ---- */

OwnState facts_state(const BodyFacts *f, SirPt pt, SirLocal local) {
    SirBlock blk = SIR_NONE;
    uint32_t idx = 0, i;
    OwnState st;
    const SirBlockData *bd;

    if (!f || !f->body || local >= f->nlocals || !f->state_entry)
        return OS_NONE;
    if (!find_block(f->body, pt, &blk, &idx))
        return OS_NONE;
    st = f->state_entry[(size_t)blk * (size_t)f->nlocals + (size_t)local];
    if (!(f->body->locals[local].flags & LF_OWNER) && st == OS_NONE)
        return OS_NONE;
    bd = &f->body->blocks[blk];
    for (i = 0; i < idx; i++)
        st = xfer_state(f->body, st, local, &bd->stmt[i]);
    return st;
}

bool facts_loan_live(const BodyFacts *f, SirPt pt, SirLoan loan) {
    SirBlock blk = SIR_NONE;
    uint32_t idx = 0, i, nw;
    const SirBlockData *bd;
    uint64_t *words;
    Bits live;
    bool r;

    if (!f || !f->body || loan >= f->nloans || !f->loan_entry)
        return false;
    if (!find_block(f->body, pt, &blk, &idx))
        return false;
    nw = (f->nloans + 63u) / 64u;
    words = (uint64_t *)base_calloc_n(nw ? nw : 1u, sizeof *words,
                                      "facts loan replay");
    if (f->loan_entry[blk] && f->loan_entry[blk]->w) {
        uint32_t nw_src = (f->loan_entry[blk]->n + 63u) / 64u;

        for (i = 0; i < nw && i < nw_src; i++)
            words[i] = f->loan_entry[blk]->w[i];
    }
    live.w = words;
    live.n = f->nloans;
    bd = &f->body->blocks[blk];
    for (i = 0; i < idx; i++) {
        xfer_loans(f->body, &live, &bd->stmt[i]);
        filter_loans(f, &live, bd->first + i + 1u);
    }
    r = bits_test(&live, loan);
    free(words);
    return r;
}

void facts_loop_invalidated(const BodyFacts *f, SirBlock header, Bits *roots) {
    uint32_t nw, i;
    Bits *lr;

    if (!roots)
        return;
    nw = roots->n ? (roots->n + 63u) / 64u : 0;
    for (i = 0; i < nw; i++)
        roots->w[i] = 0;
    if (!f || !f->body || header >= f->nblocks || !f->loop_roots)
        return;
    lr = f->loop_roots[header];
    if (!lr)
        return;
    for (i = bits_next(lr, 0); i < lr->n; i = bits_next(lr, i + 1))
        bits_set(roots, i);
}
