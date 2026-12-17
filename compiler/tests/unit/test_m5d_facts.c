/* Unit tests for the M5 body-facts scan, accessors and dump
 * (src/check/facts.c, src/check/facts_dump.c): the Mut-loan events
 * (two-phase at activation, active loans, closure and task captures), raw
 * pointer exposure, assignment roots, unsafe markers, the CSR index, state
 * and loan replay from block entry, loop-entry invalidation and the
 * deterministic --dump-facts format. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "check/facts.h"

static SirTy owner_ty(Hb *f) {
    SirTy t = HB_ty_named(f, STK_OWN, "own");

    HB_tyof(t)->needs_drop = true;
    return t;
}

/* Find the single event at PT and check its kind, root and loan. */
static void check_ev(const BodyFacts *f, SirPt pt, uint8_t kind, SirLocal root,
                     SirLoan loan) {
    uint32_t n = 0;
    const FactEvent *e = facts_at(f, pt, &n);

    CHECK_EQ_INT(n, 1);
    if (!e || n != 1)
        return;
    CHECK_EQ_INT(e->kind, kind);
    CHECK_EQ_INT(e->root, root);
    CHECK_EQ_INT(e->loan, loan);
}

static void test_events_and_replay(void) {
    Hb f;
    SirBody *b;
    SirTy own;
    SirLocal x, r, p, t, u;
    SirLoan l0, l1, l2, l3;
    SirBlock b0, b1;
    SirStmt s;
    SirLoan act[1];
    OwnInfo owni;
    LoanFlow lf;
    BodyFacts *facts;
    uint32_t n = 0, pt, prev = 0;
    const FactEvent *ev;
    Bits *loans;

    HB_init(&f);
    own = owner_ty(&f);
    b = HB_body(&f, "events");
    x = HB_local(&f, b, own, "x", LF_VAR);
    r = HB_local(&f, b, f.t_i32, "r", LF_VAR);
    p = HB_local(&f, b, f.t_i32, "p", LF_VAR);
    t = HB_local(&f, b, f.t_i32, "t", LF_VAR);
    u = HB_local(&f, b, f.t_i32, "u", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;

    l0 = HB_loan(&f, b, SB_MUT_2PHASE, LV_RECV, true, HB_place(&f, b, x));
    l1 = HB_loan(&f, b, SB_MUT, LV_USER, false, HB_place(&f, b, x));
    l2 = HB_loan(&f, b, SB_MUT, LV_CAPTURE, false, HB_place(&f, b, x));
    l3 = HB_loan(&f, b, SB_MUT, LV_TASK_CAPTURE, false, HB_place(&f, b, x));

    /* P0: x = const (assignment event with a HIR id and position). */
    s = HB_st_assign(&f, HB_place(&f, b, x),
                     HB_rv_use(&f, own, HB_op_const(f.t_i32)), 0);
    s.org = HB_org_at(&f, 42);
    s.org.pos.file = 1;
    s.org.pos.off = 7;
    HB_stmt(b, b0, s);
    /* P1: r = ref mut-two-phase x (no Mut-loan event yet). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT_2PHASE,
                                          HB_place(&f, b, x), l0), 0));
    /* P2/P3: unsafe markers. */
    HB_stmt(b, b0, HB_st_unsafe(&f, true, 0));
    HB_stmt(b, b0, HB_st_unsafe(&f, false, 0));
    /* P4: p = borrow-to-raw x. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, p),
                                HB_rv_cast(&f, f.t_i32, SCK_BORROW_TO_RAW,
                                           HB_op_copy(&f, b, x)), 0));
    /* P5: r = ^x (active Mut loan l1). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l1), 0));
    /* P6: closure capture Mut loan. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, t),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l2), 0));
    /* P7: task capture Mut loan. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, u),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, x), l3), 0));
    /* P8: r = move x (x becomes Moved). */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, r),
                                HB_rv_use(&f, own, HB_op_move(&f, b, x)), 0));
    /* P9: free x (x becomes Freed). */
    HB_stmt(b, b0, HB_st_free(&f, HB_place(&f, b, x), 0));
    /* P10 (terminator): call activating l0. */
    act[0] = l0;
    HB_term(b, b0, HB_intrin_call(&f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                                  act, 1));
    HB_term(b, b1, HB_return(&f));
    HB_finish(b);

    /* Block-entry ownership states and a loan in scope at B1's entry. */
    memset(&owni, 0, sizeof owni);
    owni.entry = arena_alloc(f.a, (size_t)b->nblocks * b->nlocals * sizeof *owni.entry);
    owni.entry[0 * b->nlocals + x] = OS_OWNED;
    owni.entry[1 * b->nlocals + x] = OS_MOVED;
    memset(&lf, 0, sizeof lf);
    loans = arena_alloc(f.a, (size_t)b->nblocks * sizeof *loans);
    loans[1] = *bits_new(f.a, b->nloans);
    bits_set(&loans[1], l3);
    lf.in_scope_entry = loans;

    facts = facts_build(NULL, b, &owni, &lf);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    CHECK(facts_body(facts) == b);

    /* P0: assignment with hir and position. */
    check_ev(facts, 0, FEV_ASSIGN, x, SIR_NONE);
    ev = facts_at(facts, 0, &n);
    CHECK_EQ_INT(ev[0].hir, 42);
    CHECK_EQ_INT(ev[0].pos.file, 1);
    CHECK_EQ_INT(ev[0].pos.off, 7);
    /* P1: assignment only; the two-phase loan is not yet created. */
    check_ev(facts, 1, FEV_ASSIGN, r, SIR_NONE);
    check_ev(facts, 2, FEV_UNSAFE_ENTER, SIR_NONE, SIR_NONE);
    check_ev(facts, 3, FEV_UNSAFE_EXIT, SIR_NONE, SIR_NONE);
    /* P4: raw exposure then assignment. */
    ev = facts_at(facts, 4, &n);
    CHECK_EQ_INT(n, 2);
    CHECK_EQ_INT(ev[0].kind, FEV_RAW_EXPOSE);
    CHECK_EQ_INT(ev[0].root, x);
    CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
    CHECK_EQ_INT(ev[1].root, p);
    /* P5: active Mut loan then assignment. */
    ev = facts_at(facts, 5, &n);
    CHECK_EQ_INT(n, 2);
    CHECK_EQ_INT(ev[0].kind, FEV_MUT_LOAN);
    CHECK_EQ_INT(ev[0].loan, l1);
    CHECK_EQ_INT(ev[0].root, x);
    CHECK_EQ_INT(ev[1].kind, FEV_ASSIGN);
    CHECK_EQ_INT(ev[1].root, r);
    /* P6/P7: closure and task capture Mut loans. */
    ev = facts_at(facts, 6, &n);
    CHECK_EQ_INT(n, 2);
    CHECK_EQ_INT(ev[0].kind, FEV_MUT_LOAN);
    CHECK_EQ_INT(ev[0].loan, l2);
    ev = facts_at(facts, 7, &n);
    CHECK_EQ_INT(n, 2);
    CHECK_EQ_INT(ev[0].kind, FEV_MUT_LOAN);
    CHECK_EQ_INT(ev[0].loan, l3);
    /* P8/P9: assignments (move and free). */
    check_ev(facts, 8, FEV_ASSIGN, r, SIR_NONE);
    /* P10 (terminator): two-phase loan activation. */
    check_ev(facts, 10, FEV_MUT_LOAN, x, l0);

    /* CSR: events across all points are ordered by point. */
    for (pt = 0; pt < b->npoints; pt++) {
        ev = facts_at(facts, pt, &n);
        if (n) {
            uint32_t i;

            for (i = 0; i < n; i++) {
                CHECK(ev[i].pt == pt);
                CHECK(ev[i].pt >= prev);
                prev = ev[i].pt;
            }
        }
    }
    CHECK(facts_at(facts, b->npoints, &n) == NULL);
    CHECK_EQ_INT(n, 0);

    /* Ownership replay from block entry. */
    CHECK_EQ_INT(facts_state(facts, 0, x), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 1, x), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, 8, x), OS_OWNED);    /* before the move */
    CHECK_EQ_INT(facts_state(facts, 9, x), OS_MOVED);    /* after the move */
    CHECK_EQ_INT(facts_state(facts, 10, x), OS_FREED);   /* after the free */
    /* B1 replays from its block entry state. */
    CHECK_EQ_INT(facts_state(facts, 11, x), OS_MOVED);
    CHECK_EQ_INT(facts_state(facts, 0, r), OS_NONE);

    /* Loan replay from block entry: generated after the REF point. */
    CHECK(!facts_loan_live(facts, 1, l0));               /* before the REF */
    CHECK(facts_loan_live(facts, 2, l0));                /* after the REF */
    CHECK(!facts_loan_live(facts, 5, l1));
    CHECK(facts_loan_live(facts, 6, l1));
    /* B1 entry carries l3 from the loan flow. */
    CHECK(facts_loan_live(facts, 11, l3));
    CHECK(!facts_loan_live(facts, 11, l1));

    /* Dump determinism and format. */
    {
        FILE *a = tmpfile(), *c = tmpfile();
        char ba[4096], bc[4096];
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
            CHECK(strncmp(ba, "facts events\n", 13) == 0);
            CHECK(strstr(ba, "P0: assign root=_0 loan=- hir=42 at=1:7\n") != NULL);
            CHECK(strstr(ba, "P2: unsafe-enter root=- loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P3: unsafe-exit root=- loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P4: raw-expose root=_0 loan=- hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P5: mut-loan root=_0 loan=l1 hir=- at=0:0\n") != NULL);
            CHECK(strstr(ba, "P10: mut-loan root=_0 loan=l0 hir=- at=0:0\n") != NULL);
        }
        if (a)
            fclose(a);
        if (c)
            fclose(c);
    }
    HB_free(&f);
}

/* A loan on a deref place is killed by an assignment to a prefix of the
 * loan's place that passes through the deref. */
static void test_loan_kill(void) {
    Hb f;
    SirBody *b;
    SirLocal x;
    SirLoan l;
    SirBlock b0;
    SirPlace dx;
    BodyFacts *facts;

    HB_init(&f);
    b = HB_body(&f, "kill");
    x = HB_local(&f, b, f.t_i32, "x", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    dx = HB_deref(&f, b, HB_place(&f, b, x), f.t_i32);
    l = HB_loan(&f, b, SB_MUT, LV_USER, false, dx);
    /* P0: r = ref mut *x. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, x),
                                HB_rv_ref(&f, f.t_i32, SB_MUT, dx, l), 0));
    /* P1: *x = const (kills l). */
    HB_stmt(b, b0, HB_st_assign(&f, dx, HB_rv_use(&f, f.t_i32,
                                                  HB_op_const(f.t_i32)), 0));
    /* P2: another assignment. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, x),
                                HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_term(b, b0, HB_return(&f));
    HB_finish(b);

    facts = facts_build(NULL, b, NULL, NULL);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    CHECK(!facts_loan_live(facts, 0, l));    /* before the REF */
    CHECK(facts_loan_live(facts, 1, l));     /* after the REF, before the kill */
    CHECK(!facts_loan_live(facts, 2, l));    /* killed by the deref assignment */
    CHECK(!facts_loan_live(facts, 3, l));
    HB_free(&f);
}

static void test_loop_invalidation(void) {
    Hb f;
    SirBody *b;
    SirLocal x, y, z, w, tmp;
    SirLoan l;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    OwnInfo owni;
    BodyFacts *facts;
    Bits *roots;

    HB_init(&f);
    b = HB_body(&f, "loop");
    x = HB_local(&f, b, f.t_i32, "x", LF_VAR);
    y = HB_local(&f, b, f.t_i32, "y", LF_VAR);
    z = HB_local(&f, b, f.t_i32, "z", LF_VAR);
    w = HB_local(&f, b, f.t_i32, "w", LF_VAR);
    tmp = HB_local(&f, b, f.t_i32, "tmp", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;

    /* B0: y = const; goto B1. */
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, y),
                                HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    /* B1 (header): z = const; switch -> B2 / B3. */
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, z),
                                HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    cs[0].value = 1;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&f, HB_op_const(f.t_i32), cs, 1, b3, SW_WHILE, 7, 7, 7));
    /* B2 (body): tmp = ^w; goto B1. */
    l = HB_loan(&f, b, SB_MUT, LV_USER, false, HB_place(&f, b, w));
    HB_stmt(b, b2, HB_st_assign(&f, HB_place(&f, b, tmp),
                                HB_rv_ref(&f, f.t_i32, SB_MUT,
                                          HB_place(&f, b, w), l), 0));
    HB_term(b, b2, HB_goto(&f, b1));
    /* B3: return. */
    HB_term(b, b3, HB_return(&f));
    sir_mark_loop_headers(b);
    HB_finish(b);
    CHECK((b->blocks[b1].flags & BF_LOOP_HEADER) != 0);

    memset(&owni, 0, sizeof owni);
    facts = facts_build(NULL, b, &owni, NULL);
    CHECK(facts != NULL);
    if (!facts) {
        HB_free(&f);
        return;
    }
    roots = bits_new(f.a, b->nlocals);
    bits_set(roots, x);                  /* cleared by the query */
    facts_loop_invalidated(facts, b1, roots);
    CHECK(!bits_test(roots, x));
    CHECK(!bits_test(roots, y));         /* assigned outside the loop */
    CHECK(bits_test(roots, z));          /* assigned in the header */
    CHECK(bits_test(roots, tmp));        /* assigned in the body */
    CHECK(bits_test(roots, w));          /* Mut-loaned in the body */

    /* A block that is not a loop header yields no roots. */
    facts_loop_invalidated(facts, b0, roots);
    CHECK(!bits_test(roots, z));
    CHECK(!bits_test(roots, w));
    HB_free(&f);
}

int main(void) {
    test_events_and_replay();
    test_loan_kill();
    test_loop_invalidation();
    TEST_MAIN_END();
}
