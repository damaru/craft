/* M5 body facts for M7 (spec/borrow-checker.md §10.12 phase 6,
 * spec/rules.md §C.3a, compiler/docs/sir.md "--dump-facts").
 *
 * `facts_build` scans the final, numbered SIR of one body and records the
 * events the ordinary-code `requires` judgment reads:
 *
 *   FEV_MUT_LOAN     every `Mut` loan creation, with the root of its place.
 *                    A two-phase loan counts as created at its activation
 *                    point (the `TM_CALL` terminator listing it in
 *                    `activate[]`), so the call's own `requires` is judged
 *                    before the loan invalidates facts.  Loans formed for
 *                    closure captures and `IN_TASK_START` captures are
 *                    ordinary `RV_REF` statements and are included.
 *   FEV_RAW_EXPOSE   a borrow-to-raw conversion (`RV_CAST SCK_BORROW_TO_RAW`
 *                    and the `raw_ptr` intrinsic), with the root of the
 *                    borrowed place.
 *   FEV_ASSIGN       every assignment, with the root of its destination: an
 *                    `ST_ASSIGN` or the destination place of a `TM_CALL`.
 *   FEV_UNSAFE_ENTER / FEV_UNSAFE_EXIT
 *                    the `ST_UNSAFE_BEGIN` / `ST_UNSAFE_END` markers.
 *
 * Events are keyed by `SirPt` and sorted (the scan walks blocks in index
 * order, and `sir_number` numbers points densely in that order); a CSR
 * index `ev_first[pt]..ev_first[pt+1]` serves `facts_at`.
 *
 * State and loan sets are stored per block entry, never per point:
 * `state_entry` copies the ownership dataflow's block-entry `OwnState`
 * table (`OwnInfo`), and `loan_entry` copies the loan-flow's block-entry
 * in-scope bitset (`LoanFlow`).  `facts_state` and `facts_loan_live` replay
 * the block's statements from the entry to the queried point:
 *
 *   ownership: a whole-local `ST_ASSIGN` sets `Owned`, a whole-local
 *     `SO_MOVE` (and every `RV_CLOSURE` capture operand) sets `Moved`,
 *     `ST_FREE` and `DROP_EXPLICIT` set `Freed`, `ST_CONSUME` sets `Moved`;
 *     scope/temp/inserted/unbound drops leave an `Owned` local `Owned`.
 *   loans: an `RV_REF` statement puts its loan in scope after its point; an
 *     assignment to a prefix of a loan's place that passes through a
 *     `PJ_DEREF` projection kills that loan.
 *
 * `facts_loop_invalidated` precomputes, for every `BF_LOOP_HEADER` block, the
 * set of roots assigned or `Mut`-loaned anywhere in the natural loop of the
 * header's back edges (C.3a loop-entry invalidation).
 *
 * The body must carry its final numbering (`sir_number`); `facts_build`
 * allocates everything in the body's arena, so the facts live as long as
 * the `SirBody`. */

#include <stdlib.h>
#include <string.h>

#include "check.h"

#include "facts.h"
#include "own.h"
#include "sir/bits.h"
#include "sir/intrin.h"
#include "sir/sir.h"

struct BodyFacts {
    const SirBody *body;
    uint32_t npoints;
    uint32_t nblocks;
    uint32_t nlocals;
    uint32_t nloans;
    FactEvent *ev;             /* sorted by pt, then recorded order */
    uint32_t *ev_first;        /* CSR offsets, npoints + 1 entries */
    uint32_t nev;
    OwnState *state_entry;     /* nblocks * nlocals */
    Bits **loan_entry;         /* per block: in-scope loans at block entry */
    Bits **loop_roots;         /* per block: loop-invalidation roots or NULL */
};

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
    if (!b || !p || p->base != PB_LOCAL || p->id == SIR_NONE || p->id >= b->nlocals)
        return SIR_NONE;
    return p->id;
}

static bool loan_is_mut(const SirLoanInfo *li) {
    return li && (li->kind == SB_MUT || li->kind == SB_MUT_2PHASE);
}

static bool loan_is_two_phase(const SirLoanInfo *li) {
    return li && (li->kind == SB_MUT_2PHASE || li->two_phase != 0);
}

/* A loan is a `Mut` loan creation that is active where it is formed (a
 * two-phase loan's creation is recorded at its activation point instead). */
static bool loan_is_active_mut(const SirLoanInfo *li) {
    return loan_is_mut(li) && !loan_is_two_phase(li);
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

/* ---- event scan ---- */

typedef struct EvScan {
    const SirBody *b;
    FactEvent *out;            /* NULL: count only */
    uint32_t idx;
    uint32_t count;
} EvScan;

static void ev_emit(EvScan *s, uint8_t kind, SirPt pt, SirLocal root,
                    SirLoan loan, HirId hir, Pos pos) {
    if (s->out) {
        FactEvent *e = &s->out[s->idx++];

        e->kind = kind;
        e->pt = pt;
        e->root = root;
        e->loan = loan;
        e->hir = hir;
        e->pos = pos;
    }
    s->count++;
}

static void scan_stmt(EvScan *s, const SirStmt *st, SirPt pt) {
    const SirBody *b = s->b;

    switch (st->kind) {
    case ST_ASSIGN: {
        const SirRvalue *rv = &st->u.assign.rv;

        if (rv->kind == RV_REF && rv->loan != SIR_NONE && rv->loan < b->nloans) {
            const SirLoanInfo *li = &b->loans[rv->loan];

            if (loan_is_active_mut(li))
                ev_emit(s, FEV_MUT_LOAN, pt, place_root_local(b, &rv->place),
                        rv->loan, st->org.hir, st->org.pos);
        }
        if (rv->kind == RV_CAST && rv->sub == SCK_BORROW_TO_RAW &&
            rv->ops && rv->n > 0)
            ev_emit(s, FEV_RAW_EXPOSE, pt, place_root_local(b, &rv->ops[0].place),
                    SIR_NONE, st->org.hir, st->org.pos);
        ev_emit(s, FEV_ASSIGN, pt, place_root_local(b, &st->u.assign.dst),
                SIR_NONE, st->org.hir, st->org.pos);
        break;
    }
    case ST_UNSAFE_BEGIN:
        ev_emit(s, FEV_UNSAFE_ENTER, pt, SIR_NONE, SIR_NONE,
                st->org.hir, st->org.pos);
        break;
    case ST_UNSAFE_END:
        ev_emit(s, FEV_UNSAFE_EXIT, pt, SIR_NONE, SIR_NONE,
                st->org.hir, st->org.pos);
        break;
    default:
        break;
    }
}

static void scan_term(EvScan *s, const SirTerm *t, SirPt pt) {
    const SirBody *b = s->b;
    uint32_t i;

    if (t->kind != TM_CALL)
        return;
    for (i = 0; i < t->u.call.nact; i++) {
        SirLoan l = t->u.call.act ? t->u.call.act[i] : SIR_NONE;

        if (l == SIR_NONE || l >= b->nloans)
            continue;
        {
            const SirLoanInfo *li = &b->loans[l];

            if (loan_is_mut(li))
                ev_emit(s, FEV_MUT_LOAN, pt, place_root_local(b, &li->place),
                        l, t->org.hir, t->org.pos);
        }
    }
    if (t->u.call.callee.kind == CL_INTRINSIC &&
        t->u.call.callee.intrinsic == IN_RAW_PTR &&
        t->u.call.args && t->u.call.nargs > 0)
        ev_emit(s, FEV_RAW_EXPOSE, pt, place_root_local(b, &t->u.call.args[0].place),
                SIR_NONE, t->org.hir, t->org.pos);
    if (place_present(b, &t->u.call.dest))
        ev_emit(s, FEV_ASSIGN, pt, place_root_local(b, &t->u.call.dest),
                SIR_NONE, t->org.hir, t->org.pos);
}

/* Scan the events of one point: statement SI of BLK, or the terminator when
 * SI == nstmt. */
static void scan_point(EvScan *s, SirBlock blk, uint32_t si) {
    const SirBlockData *bd = &s->b->blocks[blk];
    SirPt pt = bd->first + si;

    if (si < bd->nstmt)
        scan_stmt(s, &bd->stmt[si], pt);
    else
        scan_term(s, &bd->term, pt);
}

/* ---- ownership replay ---- */

static bool rv_moves_local(const SirRvalue *rv, SirLocal local) {
    uint32_t i;

    if (!rv || !rv->ops)
        return false;
    for (i = 0; i < rv->n; i++) {
        const SirOperand *op = &rv->ops[i];

        if (op->kind == SO_MOVE && place_is_whole_local(&op->place, local))
            return true;
        /* `RV_CLOSURE` operands are the capture temps and by-value captures,
         * all moved (sir.h). */
        if (rv->kind == RV_CLOSURE && place_is_whole_local(&op->place, local))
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
        if (rv_moves_local(&s->u.assign.rv, local))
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
    if (s->u.assign.rv.kind == RV_REF && s->u.assign.rv.loan != SIR_NONE)
        bits_set(live, s->u.assign.rv.loan);
    kill_loans(b, live, &s->u.assign.dst);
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
        if (rv->kind == RV_REF && rv->loan != SIR_NONE && rv->loan < b->nloans) {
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

/* ---- build ---- */

BodyFacts *facts_build(CheckCx *cx, const SirBody *b, const OwnInfo *own,
                       const LoanFlow *lf) {
    Arena *ar;
    BodyFacts *f;
    EvScan sc;
    uint32_t blk, pt, running;
    size_t nstate;

    (void)cx;
    if (!b || !b->arena)
        return NULL;
    ar = b->arena;
    f = (BodyFacts *)arena_alloc(ar, sizeof *f);
    f->body = b;
    f->npoints = b->npoints;
    f->nblocks = b->nblocks;
    f->nlocals = b->nlocals;
    f->nloans = b->nloans;

    /* Block-entry ownership states. */
    nstate = (size_t)b->nblocks * (size_t)b->nlocals;
    if (b->nblocks && b->nlocals > SIZE_MAX / (size_t)b->nblocks)
        base_alloc_too_large("body facts state table");
    f->state_entry = (OwnState *)arena_alloc(ar, nstate * sizeof *f->state_entry);
    if (own && own->entry && nstate) {
        size_t i;

        for (i = 0; i < nstate; i++)
            f->state_entry[i] = own->entry[i];
    }

    /* Block-entry in-scope loan sets. */
    f->loan_entry = (Bits **)arena_alloc(ar, (size_t)(b->nblocks ? b->nblocks : 1u) *
                                                 sizeof *f->loan_entry);
    for (blk = 0; blk < b->nblocks; blk++) {
        Bits *bb = bits_new(ar, b->nloans);

        if (lf && lf->in_scope_entry && lf->in_scope_entry[blk].w)
            bits_copy(bb, &lf->in_scope_entry[blk]);
        f->loan_entry[blk] = bb;
    }

    /* Loop-entry invalidation roots per loop header. */
    f->loop_roots = (Bits **)arena_alloc(ar, (size_t)(b->nblocks ? b->nblocks : 1u) *
                                                 sizeof *f->loop_roots);
    for (blk = 0; blk < b->nblocks; blk++) {
        if (b->blocks[blk].flags & BF_LOOP_HEADER)
            f->loop_roots[blk] = compute_loop_roots(ar, b, blk);
    }

    /* Event scan: count per point, then fill the sorted array and the CSR. */
    f->ev_first = (uint32_t *)arena_alloc(ar, ((size_t)b->npoints + 1u) *
                                                 sizeof *f->ev_first);
    memset(&sc, 0, sizeof sc);
    sc.b = b;
    running = 0;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si <= bd->nstmt; si++) {
            pt = bd->first + si;
            if (pt >= b->npoints)
                continue;           /* unnumbered or malformed block */
            if (pt != running)
                continue;           /* keep the CSR monotone */
            f->ev_first[pt] = sc.count;
            scan_point(&sc, blk, si);
            running = pt + 1u;
        }
    }
    for (pt = running; pt <= b->npoints; pt++)
        f->ev_first[pt] = sc.count;
    f->nev = sc.count;
    if (sc.count) {
        f->ev = (FactEvent *)arena_alloc(ar, (size_t)sc.count * sizeof *f->ev);
        sc.out = f->ev;
        sc.idx = 0;
        for (blk = 0; blk < b->nblocks; blk++) {
            const SirBlockData *bd = &b->blocks[blk];
            uint32_t si;

            for (si = 0; si <= bd->nstmt; si++) {
                pt = bd->first + si;
                if (pt >= b->npoints || f->ev_first[pt] == f->ev_first[pt + 1u])
                    continue;
                scan_point(&sc, blk, si);
            }
        }
    }
    return f;
}

/* ---- accessors ---- */

const SirBody *facts_body(const BodyFacts *f) {
    return f ? f->body : NULL;
}

const FactEvent *facts_at(const BodyFacts *f, SirPt pt, uint32_t *n) {
    uint32_t a, b;

    if (n)
        *n = 0;
    if (!f || pt >= f->npoints || !f->ev_first)
        return NULL;
    a = f->ev_first[pt];
    b = f->ev_first[pt + 1u];
    if (b <= a || !f->ev)
        return NULL;
    if (n)
        *n = b - a;
    return &f->ev[a];
}

OwnState facts_state(const BodyFacts *f, SirPt pt, SirLocal local) {
    SirBlock blk = SIR_NONE;
    uint32_t idx = 0, i;
    OwnState st;
    const SirBlockData *bd;

    if (!f || !f->body || local >= f->nlocals)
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

    if (!f || !f->body || loan >= f->nloans)
        return false;
    if (!find_block(f->body, pt, &blk, &idx))
        return false;
    nw = (f->nloans + 63u) / 64u;
    words = (uint64_t *)base_calloc_n(nw ? nw : 1u, sizeof *words,
                                      "facts loan replay");
    if (f->loan_entry && f->loan_entry[blk] && f->loan_entry[blk]->w) {
        uint32_t nw_src = (f->loan_entry[blk]->n + 63u) / 64u;

        for (i = 0; i < nw && i < nw_src; i++)
            words[i] = f->loan_entry[blk]->w[i];
    }
    live.w = words;
    live.n = f->nloans;
    bd = &f->body->blocks[blk];
    for (i = 0; i < idx; i++)
        xfer_loans(f->body, &live, &bd->stmt[i]);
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
