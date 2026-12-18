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
 * State and loan sets are attached per block entry by `facts_state.c`
 * (`facts_state_attach`): the ownership dataflow's block-entry `OwnState`
 * table (`OwnInfo`), the loan-flow block-entry in-scope bitsets (`LoanFlow`)
 * and, when present, the solved region table for the per-point loan-region
 * filter.  `facts_state`, `facts_loan_live` and `facts_loop_invalidated`
 * (in `facts_state.c`) replay from the block entry to the queried point and
 * return the loop-header invalidation roots; no per-point table is stored.
 *
 * The body must carry its final numbering (`sir_number`); `facts_build`
 * allocates everything in the body's arena, so the facts live as long as
 * the `SirBody`. */

#include <stdlib.h>
#include <string.h>

#include "check.h"

#include "facts_int.h"
#include "own.h"
#include "sir/bits.h"
#include "sir/intrin.h"
#include "sir/sir.h"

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

static bool loan_is_two_phase(const SirLoanInfo *li) {
    return li && (li->kind == SB_MUT_2PHASE || li->two_phase != 0);
}

/* A loan is a `Mut` loan creation that is active where it is formed (a
 * two-phase loan's creation is recorded at its activation point instead). */
static bool loan_is_active_mut(const SirLoanInfo *li) {
    return loan_is_mut(li) && !loan_is_two_phase(li);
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

/* ---- build ---- */

BodyFacts *facts_build(CheckCx *cx, const SirBody *b, const OwnInfo *own,
                       const LoanFlow *lf) {
    Arena *ar;
    BodyFacts *f;
    EvScan sc;
    uint32_t blk, pt, running;

    (void)cx;
    if (!b || !b->arena)
        return NULL;
    ar = b->arena;
    f = (BodyFacts *)arena_alloc(ar, sizeof *f);
    if (!f)
        return NULL;
    f->body = b;
    f->npoints = b->npoints;
    f->nblocks = b->nblocks;
    f->nlocals = b->nlocals;
    f->nloans = b->nloans;
    f->ev = NULL;
    f->ev_first = NULL;
    f->nev = 0;
    f->state_entry = NULL;
    f->loan_entry = NULL;
    f->loop_roots = NULL;
    f->regions = NULL;
    f->loan_var = NULL;

    facts_state_attach(f, ar, own, lf);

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
