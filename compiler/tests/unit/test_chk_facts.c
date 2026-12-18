/* Unit checks for the M5d body-facts interface (src/check/facts.c,
 * facts_dump.c) on hand-built SIR (tests/unit/sirfix.h):
 *   - event scan: two-phase Mut loan at its activation call terminator,
 *     active Mut loan at its REF, raw-pointer exposure from RV_CAST and the
 *     raw_ptr intrinsic, unsafe region markers, closure- and task-capture
 *     Mut loans, assignment roots and HIR/position provenance;
 *   - replay from block entry: ownership state and live loan sets are stored
 *     per block entry and replayed to a queried point;
 *   - loop-entry invalidation: assigned and Mut-loaned roots of the natural
 *     loop (statements and the call terminator);
 *   - the CSR event index ordering and the deterministic facts dump. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "check/facts.h"

static SirTy own_i32(Hb *f) {
    SirTy t = HB_ty_named(f, STK_OWN, "own");

    HB_tyof(t)->needs_drop = true;
    return t;
}

static const FactEvent *one_event(const BodyFacts *f, SirPt pt, uint8_t kind) {
    uint32_t n = 0;
    const FactEvent *e = facts_at(f, pt, &n);

    CHECK_EQ_INT(n, 1);
    if (!e || n != 1)
        return NULL;
    CHECK_EQ_INT(e->kind, kind);
    CHECK_EQ_INT(e->pt, pt);
    return e;
}

/* ---- events: activation, raw exposure, unsafe marks, captures ---- */

static void test_event_scan(void) {
    Hb f;
    SirBody *b;
    SirTy own;
    SirLocal x, r, p, q, t, u;
    SirLoan l0, l1, l2, l3;
    SirBlock b0, b1;
    SirStmt s;
    SirLoan act[1];
    OwnInfo owni;
    LoanFlow lf;
    Bits *loans;
    BodyFacts *facts;
    uint32_t n = 0, pt, prev = 0;
    const FactEvent *ev;

    HB_init(&f);
    own = own_i32(&f);
    b = HB_body(&f, "facts_events");
    x = HB_local(&f, b, own, "x", LF_VAR);
    r = HB_local(&f, b, f.t_i32, "r", LF_VAR);
    p = HB_local(&f, b, f.t_i32, "p", LF_VAR);
    q = HB_local(&f, b, f.t_i32, "q", LF_VAR);
    t = HB_local(&f, b, f.t_i32, "t", LF_VAR);
    u = HB_local(&f, b, f.t_i32, "u", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;

    l0 = HB_loan(&f, b, SB_MUT_2PHASE, LV_RECV, true, HB_place(&f, b, x));
    l1 = HB_loan(&f, b, SB_MUT, LV_USER, false, HB_place(&f, b, x));
    l2 = HB_loan(&f, b, SB_MUT, LV_CAPTURE, false, HB_place(&f, b, x));
    l3 = HB_loan(&f, b, SB_MUT, LV_TASK_CAPTURE, false, HB_place(&f, b, x));

    /* P0: x = const with HIR id and position provenance. */
    s = HB_st_assign(&f, HB_place(&f, b, x),
                     HB_rv_use(&f, own, HB_op_const(f.t_i32)), 0);
    s.org = HB_org_at(&f, 42);
    s.org.pos.file = 1;
    s.org.pos.off = 7;
    HB_stmt(b, b0, s);
    /* P1: r = ref two-phase mut x: reserved, not yet a Mut-loan event. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT_2PHASE,
                                          HB_place(&f, b, x), l0), 0));
    /* P2/P3: unsafe region markers. */
    HB_stmt(b, b0, HB_st_unsafe(&f, true, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, false, 0));
    /* P4: p = borrow-to-raw x. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, p),
                                HB_rv_cast(&f, f.t_i32, SCK_BORROW_TO_RAW,
                                           HB_op_const(f.t_i32)), 0));
    /* P5: r = ^x (active Mut loan l1). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l1), 0));
    /* P6: closure capture Mut loan l2. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, t),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l2), 0));
    /* P7: task capture Mut loan l3. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, u),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l3), 0));
    /* P8: x moves into q. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, q),
                                HB_rv_use(&f, own, HB_op_move(&f, b, x)), 0));
    /* P9: free x. */
    HB_stmt(b, b0, HB_st_free(&f, HB_place(&f, b, x), 0));
    /* P10 (terminator): call activating l0 and writing dest t. */
    act[0] = l0;
    HB_term(b, b0, HB_intrin_call(&f, IN_TASK_START, NULL, 0,
                                  HB_place(&f, b, t), b1, act, 1));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);
    CHECK_EQ_INT(b->npoints, 12);

    /* Entry states: x is Owned in B0 and Freed in B1; loan l2 is in scope
     * at B1's entry. */
    memset(&owni, 0, sizeof owni);
    owni.entry = arena_alloc(f.a, (size_t)b->nblocks * b->nlocals * sizeof *owni.entry);
    owni.entry[0 * b->nlocals + x] = OS_OWNED;
    owni.entry[1 * b->nlocals + x] = OS_FREED;
    memset(&lf, 0, sizeof lf);
    loans = arena_alloc(f.a, (size_t)b->nblocks * sizeof *loans);
    loans[1] = *bits_new(f.a, b->nloans);
    bits_set(&loans[1], l2);
    lf.in_scope_entry = loans;

    facts = facts_build(NULL, b, &owni, &lf);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    CHECK(facts_body(facts) == b);

    /* P0: assignment, HIR id, position. */
    ev = one_event(facts, 0, FEV_ASSIGN);
    if (ev) {
        CHECK_EQ_INT(ev->root, x);
        CHECK_EQ_INT(ev->loan, SIR_NONE);
        CHECK_EQ_INT(ev->hir, 42);
        CHECK_EQ_INT(ev->pos.file, 1);
        CHECK_EQ_INT(ev->pos.off, 7);
    }
    /* P1: the two-phase loan is not created at its REF. */
    ev = one_event(facts, 1, FEV_ASSIGN);
    if (ev)
        CHECK_EQ_INT(ev->root, r);
    /* P2/P3: unsafe markers. */
    ev = one_event(facts, 2, FEV_UNSAFE_ENTER);
    if (ev)
        CHECK_EQ_INT(ev->root, SIR_NONE);
    ev = one_event(facts, 3, FEV_UNSAFE_EXIT);
    if (ev)
        CHECK_EQ_INT(ev->root, SIR_NONE);
    /* P4: raw exposure then assignment. */
    ev = facts_at(facts, 4, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2) {
        CHECK_EQ_INT(ev[0].kind, FEV_RAW_EXPOSE);
        CHECK_EQ_INT(ev[0].root, x);
        CHECK_EQ_INT(ev[0].loan, SIR_NONE);
        CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
        CHECK_EQ_INT(ev[1].root, p);
    }
    /* P5: active Mut loan then assignment. */
    ev = facts_at(facts, 5, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2) {
        CHECK_EQ_INT(ev[0].kind, FEV_MUT_LOAN);
        CHECK_EQ_INT(ev[0].root, x);
        CHECK_EQ_INT(ev[0].loan, l1);
        CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
        CHECK_EQ_INT(ev[1].root, r);
    }
    /* P6/P7: closure and task capture Mut loans (LV_CAPTURE, LV_TASK_CAPTURE). */
    ev = facts_at(facts, 6, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2 && ev[0].kind == FEV_MUT_LOAN) {
        CHECK_EQ_INT(ev[0].loan, l2);
        CHECK_EQ_INT(ev[0].root, x);
    }
    ev = facts_at(facts, 7, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2 && ev[0].kind == FEV_MUT_LOAN) {
        CHECK_EQ_INT(ev[0].loan, l3);
        CHECK_EQ_INT(ev[0].root, x);
    }
    /* P8/P9: assignments (move and free). */
    ev = one_event(facts, 8, FEV_ASSIGN);
    if (ev)
        CHECK_EQ_INT(ev->root, q);
    /* P10 (terminator): two-phase activation at the call, then call dest. */
    ev = facts_at(facts, 10, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2) {
        CHECK_EQ_INT(ev[0].kind, FEV_MUT_LOAN);
        CHECK_EQ_INT(ev[0].loan, l0);
        CHECK_EQ_INT(ev[0].root, x);
        CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
        CHECK_EQ_INT(ev[1].root, t);
    }

    /* CSR ordering: points increase and events are stored by point. */
    prev = 0;
    for (pt = 0; pt < b->npoints; pt++) {
        ev = facts_at(facts, pt, &n);
        for (uint32_t i = 0; ev && i < n; i++) {
            CHECK_EQ_INT(ev[i].pt, pt);
            CHECK(ev[i].pt >= prev);
            prev = ev[i].pt;
        }
    }
    CHECK(facts_at(facts, b->npoints, &n) == NULL);
    CHECK_EQ_INT(n, 0);

    /* Ownership replay from block entry: before/after the move and free. */
    CHECK_EQ_INT(facts_state(facts, 0, x), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 8, x), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 9, x), OS_MOVED);
    CHECK_EQ_INT(facts_state(facts, 10, x), OS_FREED);
    /* B1 replays from its own entry state (OS_FREED). */
    CHECK_EQ_INT(facts_state(facts, 11, x), OS_FREED);
    CHECK_EQ_INT(facts_state(facts, 0, r), OS_NONE);

    /* Loan replay from block entry: l0 is in scope after its REF and l3
     * remains live at B1's entry from the loan flow. */
    CHECK(!facts_loan_live(facts, 1, l0));
    CHECK(facts_loan_live(facts, 2, l0));
    CHECK(!facts_loan_live(facts, 6, l2));
    CHECK(facts_loan_live(facts, 7, l2));
    CHECK(facts_loan_live(facts, 11, l2));
    CHECK(!facts_loan_live(facts, 11, l1));

    /* Dump is deterministic and names every recorded event. */
    {
        FILE *a = tmpfile(), *c = tmpfile();
        char ba[8192], bc[8192];
        size_t na, nc;

        CHECK(a && c);
        if (a && c) {
            facts_dump(a, facts);
            facts_dump(c, facts);
            rewind(a);
            rewind(c);
            na = fread(ba, 1, sizeof ba - 1, a);
            nc = fread(bc, 1, sizeof bc - 1, c);
            ba[na] = 0;
            bc[nc] = 0;
            CHECK(na == nc);
            CHECK_EQ_STR(ba, bc);
            CHECK(strncmp(ba, "facts facts_events\n", 19) == 0);
            CHECK(strstr(ba, "P0: assign root=_0 loan=- hir=42 at=1:7\n") != NULL);
            CHECK(strstr(ba, "P2: unsafe-enter root=- loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P3: unsafe-exit root=- loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P4: raw-expose root=_0 loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P5: mut-loan root=_0 loan=l1 hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P6: mut-loan root=_0 loan=l2 hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P7: mut-loan root=_0 loan=l3 hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P10: mut-loan root=_0 loan=l0 hir=- at=0:0\n") != NULL);
        }
        if (a)
            fclose(a);
        if (c)
            fclose(c);
    }
    HB_free(&f);
}

/* raw_ptr intrinsic terminator emits FEV_RAW_EXPOSE with the source root,
 * and a call destination emits FEV_ASSIGN. */
static void test_raw_ptr_term(void) {
    Hb f;
    SirBody *b;
    SirTy arr;
    SirLocal a, p;
    SirBlock b0, b1;
    SirOperand arg[1];
    BodyFacts *facts;
    const FactEvent *ev;
    uint32_t n = 0;

    HB_init(&f);
    arr = HB_array(&f, f.t_i32, 4);
    b = HB_body(&f, "raw_term");
    a = HB_local(&f, b, arr, "a", LF_VAR);
    p = HB_local(&f, b, HB_ptr(&f, f.t_i32), "p", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    arg[0] = HB_op_copy(&f, b, a);
    HB_term(b, b0, HB_intrin_call(&f, IN_RAW_PTR, arg, 1,
                                  HB_place(&f, b, p), b1, NULL, 0));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);

    facts = facts_build(NULL, b, NULL, NULL);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    ev = facts_at(facts, 0, &n);
    CHECK_EQ_INT(n, 2);
    if (ev && n == 2) {
        CHECK_EQ_INT(ev[0].kind, FEV_RAW_EXPOSE);
        CHECK_EQ_INT(ev[0].root, a);
        CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
        CHECK_EQ_INT(ev[1].root, p);
    }
    HB_free(&f);
}

/* A closure rvalue moves its capture operands, and a capture REF loan is
 * replayed from block entry through the point that creates it. */
static void test_closure_replay(void) {
    Hb f;
    SirBody *b;
    SirTy own, clo;
    SirLocal cap, tmp, fv;
    SirLoan l;
    SirBlock b0, b1;
    SirOperand caps[2];
    OwnState entry[2 * 4];
    LoanFlow lf;
    Bits *loans;
    BodyFacts *facts;

    HB_init(&f);
    own = own_i32(&f);
    clo = HB_wrap(&f, STK_CLOSURE_REF, f.t_i32);
    b = HB_body(&f, "closure_replay");
    cap = HB_local(&f, b, own, "cap", LF_VAR);
    tmp = HB_local(&f, b, HB_ref(&f, f.t_i32), "tmp", LF_VAR);
    fv = HB_local(&f, b, clo, "fv", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&f, b, SB_MUT, LV_CAPTURE, false, HB_place(&f, b, cap));
    /* P0: tmp = ref mut cap (closure capture loan). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, tmp),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, cap), l), 0));
    /* P1: fv = closure(tmp, cap): both moved. */
    caps[0] = HB_op_copy(&f, b, tmp);
    caps[1] = HB_op_copy(&f, b, cap);
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, fv),
                                HB_rv_closure(&f, clo, 0, caps, 2), 0));
    /* P2: assignment to something else (keeps a following point query). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, fv),
                                HB_rv_use(&f, clo, HB_op_copy(&f, b, fv)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);

    memset(entry, 0, sizeof entry);
    entry[0 * b->nlocals + cap] = OS_OWNED;
    entry[0 * b->nlocals + tmp] = OS_NONE;
    entry[1 * b->nlocals + cap] = OS_NONE;   /* B1 entry: already moved */
    memset(&lf, 0, sizeof lf);
    loans = arena_alloc(f.a, (size_t)b->nblocks * sizeof *loans);
    loans[0] = *bits_new(f.a, b->nloans);
    loans[1] = *bits_new(f.a, b->nloans);
    bits_set(&loans[1], l);
    lf.in_scope_entry = loans;
    {
        OwnInfo owni;

        owni.entry = entry;
        owni.move_site = NULL;
        facts = facts_build(NULL, b, &owni, &lf);
    }
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    /* cap moves at P1: before P1 it is Owned, at P2 it is Moved. */
    CHECK_EQ_INT(facts_state(facts, 0, cap), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 1, cap), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 2, cap), OS_MOVED);
    /* The capture loan is live after P0 and replayed from B1 entry. */
    CHECK(facts_loan_live(facts, 1, l));
    CHECK(facts_loan_live(facts, 3, l));     /* B1 entry bit */
    /* B1's own entry state (OS_NONE for cap, treated as non-owner) replays
     * trivially; the query reaches B1's point. */
    CHECK_EQ_INT(facts_state(facts, 4, cap), OS_NONE);
    HB_free(&f);
}

/* A loop header's invalidation set includes statement assignments, Mut loan
 * roots and call terminator destination/activation roots, and excludes
 * assignments outside the natural loop. */
static void test_loop_invalidation(void) {
    Hb f;
    SirBody *b;
    SirLocal x, y, z, w, out, tmp;
    SirLoan l;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    SirLoan act[1];
    BodyFacts *facts;
    Bits *roots;

    HB_init(&f);
    b = HB_body(&f, "loop_facts");
    x = HB_local(&f, b, f.t_i32, "x", LF_VAR);
    y = HB_local(&f, b, f.t_i32, "y", LF_VAR);
    z = HB_local(&f, b, f.t_i32, "z", LF_VAR);
    w = HB_local(&f, b, f.t_i32, "w", LF_VAR);
    out = HB_local(&f, b, f.t_i32, "out", LF_VAR);
    tmp = HB_local(&f, b, f.t_i32, "tmp", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;

    /* B0 outside the loop: y = const; goto B1. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, y),
                                HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    /* B1 (header): z = const; switch -> B2 / B3. */
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, z),
                                HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    cs[0].value = 1;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&f, HB_op_const(f.t_i32), cs, 1, b3,
                             SW_WHILE, 7, 7, 7));
    /* B2 (body): tmp = ^w (Mut loan); call activating l2 and writing out. */
    l = HB_loan(&f, b, SB_MUT, LV_USER, false, HB_place(&f, b, w));
    HB_stmt(b, b2, HB_st_assign(&f, HB_place(&f, b, tmp),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, w), l), 0));
    {
        SirLoan l2 = HB_loan(&f, b, SB_MUT_2PHASE, LV_RECV, true,
                             HB_place(&f, b, x));

        act[0] = l2;
        HB_term(b, b2, HB_intrin_call(&f, IN_TASK_START, NULL, 0,
                                      HB_place(&f, b, out), b1, act, 1));
    }
    /* B3: return. */
    HB_term(b, b3, HB_return(&f));
    sir_mark_loop_headers(b);
    HB_finish(b);
    CHECK((b->blocks[b1].flags & BF_LOOP_HEADER) != 0);

    facts = facts_build(NULL, b, NULL, NULL);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    roots = bits_new(f.a, b->nlocals);
    bits_set(roots, y);                  /* cleared by the query */
    facts_loop_invalidated(facts, b1, roots);
    CHECK(!bits_test(roots, y));         /* assigned outside the loop */
    CHECK(bits_test(roots, z));          /* assigned in the header */
    CHECK(bits_test(roots, tmp));        /* assigned in the body */
    CHECK(bits_test(roots, w));          /* Mut-loaned in the body */
    CHECK(bits_test(roots, out));        /* call destination in the body */
    CHECK(bits_test(roots, x));          /* call-activated loan root */

    /* A non-header block yields no roots. */
    facts_loop_invalidated(facts, b0, roots);
    CHECK(!bits_test(roots, z));
    CHECK(!bits_test(roots, out));
    HB_free(&f);
}

/* A deref-prefix assignment kills a loan; the replay starts from the block
 * entry, so a query before the kill still reports the loan live. */
static void test_replay_kill(void) {
    Hb f;
    SirBody *b;
    SirLocal x, r;
    SirLoan l;
    SirBlock b0, b1;
    SirPlace dx;
    BodyFacts *facts;

    HB_init(&f);
    b = HB_body(&f, "kill_facts");
    x = HB_local(&f, b, f.t_i32, "x", LF_VAR);
    r = HB_local(&f, b, HB_ref(&f, f.t_i32), "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    dx = HB_deref(&f, b, HB_place(&f, b, x), f.t_i32);
    l = HB_loan(&f, b, SB_MUT, LV_USER, false, dx);
    /* P0: r = ref mut *x. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT, dx, l), 0));
    /* P1: *x = const (kills l). */
    HB_stmt(b, b0, HB_st_assign(&f, dx, HB_rv_use(&f, f.t_i32,
                                                  HB_op_const(f.t_i32)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);

    facts = facts_build(NULL, b, NULL, NULL);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    CHECK(!facts_loan_live(facts, 0, l));    /* before the REF */
    CHECK(facts_loan_live(facts, 1, l));     /* after REF, before the kill */
    CHECK(!facts_loan_live(facts, 2, l));    /* killed by the deref assignment */
    CHECK(!facts_loan_live(facts, 3, l));    /* B1 entry + return */
    HB_free(&f);
}

/* When the loan flow carries its solved region table, replay applies the
 * per-point loan-region filter: a loan created inside a block is reported
 * live only while the queried point is in its solved region. */
static void test_replay_region_filter(void) {
    Hb f;
    SirBody *b;
    SirTy x_ty, r_ty;
    SirLocal x, r, y;
    SirLoan l;
    SirBlock b0, b1;
    LoanFlow lf;
    RegionCx rcx;
    BodyFacts *facts;
    SirSlot slot = { SRK_ELIDED, 0, 0 };
    uint32_t i;

    HB_init(&f);
    x_ty = own_i32(&f);
    r_ty = HB_ref(&f, f.t_i32);
    HB_tyof(r_ty)->slots = &slot;
    HB_tyof(r_ty)->nslots = 1;
    b = HB_body(&f, "region_filter");
    x = HB_local(&f, b, x_ty, "x", LF_VAR);
    r = HB_local(&f, b, r_ty, "r", LF_VAR);
    y = HB_local(&f, b, f.t_i32, "y", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&f, b, SB_MUT, LV_USER, false, HB_place(&f, b, x));
    /* P0: r = ref mut x (creates l).  P1: y = 1.  P2: return. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l), 0));
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, y),
                                HB_rv_use(&f, f.t_i32,
                                          HB_op_const(f.t_i32)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);

    memset(&lf, 0, sizeof lf);
    memset(&rcx, 0, sizeof rcx);
    rcx.body = b;
    rcx.nvars = 1;
    rcx.nelem = b->npoints;
    rcx.val = arena_alloc(f.a, sizeof *rcx.val);
    rcx.val[0] = *bits_new(f.a, b->npoints);
    /* Region value contains points 0 and 1 but not point 2. */
    bits_set(&rcx.val[0], 0);
    bits_set(&rcx.val[0], 1);
    rcx.local_var0 = arena_alloc(f.a, (size_t)b->nlocals * sizeof *rcx.local_var0);
    rcx.local_nslots = arena_alloc(f.a, (size_t)b->nlocals * sizeof *rcx.local_nslots);
    for (i = 0; i < b->nlocals; i++) {
        rcx.local_var0[i] = 0;
        rcx.local_nslots[i] = 0;
    }
    rcx.local_nslots[r] = 1;
    lf.regions = &rcx;

    facts = facts_build(NULL, b, NULL, &lf);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    CHECK(!facts_loan_live(facts, 0, l));    /* before REF */
    CHECK(facts_loan_live(facts, 1, l));     /* in region at P1 */
    CHECK(!facts_loan_live(facts, 2, l));    /* filtered at P2 */
    HB_free(&f);
}

int main(void) {
    test_event_scan();
    test_raw_ptr_term();
    test_closure_replay();
    test_loop_invalidation();
    test_replay_kill();
    test_replay_region_filter();
    TEST_MAIN_END();
}
