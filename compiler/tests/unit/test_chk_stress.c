/* M5e e33 unit checks: robustness and scale (spec/borrow-checker.md §10.12;
 * plan Requirement 28).  A generated body with 5,000 statements, 400 locals
 * (including a loop, a set of reference locals with 20 shared loans, and one
 * owner local) is run through sir_verify, moves_run, regions_run,
 * conflict_run and facts_build; the facts are then queried at points inside
 * the loop and after the loop, and the loop-entry invalidation roots are
 * checked.  The whole run must finish in a generous wall-clock bound under
 * ASan/UBSan (the specification target is under 2 s without sanitizers), with
 * no leaks or sanitizer reports. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "harness.h"
#include "sirfix.h"

#include "base.h"
#include "check/check.h"
#include "check/facts.h"
#include "check/own.h"
#include "check/region.h"
#include "sir/bits.h"
#include "sir/sir.h"

#define NX 379
#define NR 20
#define NLOC 400
#define NSTMT 5000
#define NLOOP 4400

static double now_sec(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static SirTy ref_slot_ty(Hb *f, const char *name) {
    SirTy t = HB_ty_named(f, STK_REF, name);
    SirSlot sl = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);

    HB_set_slots(f, t, &sl, 1, NULL);
    return t;
}

static SirStmt mk_assign_const(Hb *f, SirBody *b, SirLocal dst, SirTy ty) {
    return HB_st_assign(f, HB_place(f, b, dst),
                        HB_rv_use(f, ty, HB_op_const(ty)), 0);
}

static SirStmt mk_assign_copy(Hb *f, SirBody *b, SirLocal dst, SirLocal src,
                              SirTy ty) {
    return HB_st_assign(f, HB_place(f, b, dst),
                        HB_rv_use(f, ty, HB_op_copy(f, b, src)), 0);
}

static void test_stress_body(void) {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    FileId fa;
    SirBody *b;
    SirTy ref_ty, own_ty;
    SirLocal xs[NX];
    SirLocal rs[NR];
    SirLocal o;
    SirBlock b0, bhead, bbody, bafter;
    SirLoan loans[NR];
    int i;
    double t0, elapsed;
    OwnInfo own;
    RegionCx rcx;
    LoanFlow lf;
    BodyFacts *facts;
    Bits *roots;
    uint32_t ref0_pt, read0_pt, free_pt, after_free_pt;
    uint32_t bafter_first;
    static const char *txt =
        "0123456789\n0123456789\n0123456789\n0123456789\n"
        "0123456789\n0123456789\n0123456789\n0123456789\n";

    t0 = now_sec();
    memset(&f, 0, sizeof f);
    HB_init(&f);
    sm = srcmap_new();
    fa = srcmap_add(sm, "stress.craft", txt, strlen(txt));
    f.at.file = fa;
    f.at.off = 0;
    d = diags_new(sm);
    HB_cx(&f, &cx, d);
    ref_ty = ref_slot_ty(&f, "ref");
    own_ty = HB_own(&f, f.t_i32);

    b = HB_body(&f, "stress");
    b0 = HB_block(b);
    bhead = HB_block(b);
    bbody = HB_block(b);
    bafter = HB_block(b);
    b->entry = b0;
    CHECK_EQ_INT(b->nblocks, 4);

    for (i = 0; i < NX; i++) {
        char nm[24];

        snprintf(nm, sizeof nm, "x%d", i);
        xs[i] = HB_local(&f, b, f.t_i32, nm, LF_VAR);
    }
    for (i = 0; i < NR; i++) {
        char nm[24];

        snprintf(nm, sizeof nm, "r%d", i);
        rs[i] = HB_local(&f, b, ref_ty, nm, LF_VAR);
    }
    o = HB_local(&f, b, own_ty, "o", LF_VAR);
    CHECK_EQ_INT(b->nlocals, NLOC);

    /* b0 (380 statements): initialise the 379 i32 locals and the owner. */
    for (i = 0; i < NX; i++) {
        SirStmt s = mk_assign_const(&f, b, xs[i], f.t_i32);

        s.org.pos.file = fa;
        s.org.pos.off = (uint32_t)(2 + i % 180);
        HB_stmt(b, b0, s);
    }
    {
        SirStmt s = mk_assign_const(&f, b, o, own_ty);

        s.org.pos.file = fa;
        s.org.pos.off = 2;
        HB_stmt(b, b0, s);
    }
    HB_term(b, b0, HB_goto(&f, bhead));

    /* bhead (0 statements): loop test, case 0 stays in the loop. */
    {
        SirCase cs[1];

        cs[0].value = 0;
        cs[0].target = bbody;
        HB_term(b, bhead,
                HB_switch(&f, HB_op_const(f.t_bool), cs, 1, bafter, SW_WHILE,
                          SIR_NONE, SIR_NONE, SIR_NONE));
    }

    /* bbody (4,400 statements): assignments among the i32 locals. */
    for (i = 0; i < NLOOP; i++) {
        SirStmt s = mk_assign_copy(&f, b, xs[i % NX],
                                   xs[(i * 7 + 13) % NX], f.t_i32);

        s.org.pos.file = fa;
        s.org.pos.off = (uint32_t)(2 + (i % 180));
        HB_stmt(b, bbody, s);
    }
    HB_term(b, bbody, HB_goto(&f, bhead));

    /* bafter (220 statements): 179 assignments, 20 shared borrows into r_j,
     * 20 reads of r_j, then free(o). */
    for (i = 0; i < 179; i++) {
        SirStmt s = mk_assign_copy(&f, b, xs[20 + (i % (NX - 20))],
                                   xs[(i * 11 + 3) % NX], f.t_i32);

        s.org.pos.file = fa;
        s.org.pos.off = (uint32_t)(2 + i % 180);
        HB_stmt(b, bafter, s);
    }
    for (i = 0; i < NR; i++) {
        SirStmt s;

        loans[i] = HB_loan(&f, b, SB_SHARED, LV_USER, false,
                           HB_place(&f, b, xs[i]));
        s = HB_st_assign(&f, HB_place(&f, b, rs[i]),
                         HB_rv_ref(&f, ref_ty, SB_SHARED,
                                   HB_place(&f, b, xs[i]), loans[i]), 0);
        s.org.pos.file = fa;
        s.org.pos.off = (uint32_t)(2 + i % 180);
        HB_stmt(b, bafter, s);
    }
    for (i = 0; i < NR; i++) {
        SirStmt s = mk_assign_copy(&f, b, xs[100 + i], rs[i], f.t_i32);

        s.org.pos.file = fa;
        s.org.pos.off = (uint32_t)(2 + i % 180);
        HB_stmt(b, bafter, s);
    }
    {
        SirStmt s = HB_st_free(&f, HB_place(&f, b, o), 0);

        s.org.pos.file = fa;
        s.org.pos.off = 2;
        HB_stmt(b, bafter, s);
    }
    {
        SirTerm tm = HB_return(&f);

        tm.org.pos.file = fa;
        tm.org.pos.off = 2;
        HB_term(b, bafter, tm);
    }

    CHECK_EQ_INT(b->blocks[b0].nstmt, 380);
    CHECK_EQ_INT(b->blocks[bhead].nstmt, 0);
    CHECK_EQ_INT(b->blocks[bbody].nstmt, NLOOP);
    CHECK_EQ_INT(b->blocks[bafter].nstmt, 220);
    CHECK_EQ_INT(b->blocks[b0].nstmt + b->blocks[bhead].nstmt +
                 b->blocks[bbody].nstmt + b->blocks[bafter].nstmt, NSTMT);
    CHECK_EQ_INT(HB_finish(b), NSTMT + 4);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    CHECK_EQ_INT(b->npoints, NSTMT + 4);

    /* Ownership dataflow (also marks the loop header). */
    memset(&own, 0, sizeof own);
    own.entry = (OwnState *)base_calloc_n((size_t)b->nblocks * b->nlocals,
                                          sizeof *own.entry, "stress own");
    own.move_site = (SirPt *)base_calloc_n((size_t)b->nblocks * b->nlocals,
                                           sizeof *own.move_site,
                                           "stress move site");
    CHECK_EQ_INT(moves_run(&cx, b, &own), 0);

    /* Region inference, conflict check and facts. */
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(regions_run(&cx, b, &rcx, &lf), 0);
    CHECK_EQ_INT(conflict_run(&cx, b, &rcx, &lf), 0);
    facts = facts_build(&cx, b, &own, &lf);
    CHECK(facts != NULL);
    if (!facts) {
        free(own.entry);
        free(own.move_site);
        diags_free(d);
        srcmap_free(sm);
        HB_free(&f);
        return;
    }

    bafter_first = b->blocks[bafter].first;
    ref0_pt = bafter_first + 179;            /* r0 = &x0 */
    read0_pt = bafter_first + 199;           /* x100 = r0 */
    free_pt = bafter_first + 219;            /* free(o) */
    after_free_pt = free_pt + 1;             /* return point */

    /* Ownership state replay: o is Owned after initialisation and before the
     * free, Freed after it; the non-owner x0 is not tracked. */
    CHECK_EQ_INT(facts_state(facts, 0, o), OS_NONE);
    CHECK_EQ_INT(facts_state(facts, 380, o), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, b->blocks[bbody].first + 100, o),
                 OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, free_pt, o), OS_OWNED);
    CHECK_EQ_INT(facts_state(facts, after_free_pt, o), OS_FREED);
    CHECK_EQ_INT(facts_state(facts, b->blocks[bbody].first + 100, xs[0]),
                 OS_NONE);

    /* Loan replay: l0 is not live before its REF, live after it and at its
     * last use, and dead once r0's region ends after the use. */
    CHECK(!facts_loan_live(facts, ref0_pt, loans[0]));
    CHECK(facts_loan_live(facts, ref0_pt + 1, loans[0]));
    CHECK(facts_loan_live(facts, read0_pt, loans[0]));
    CHECK(!facts_loan_live(facts, read0_pt + 1, loans[0]));

    /* Loop-entry invalidation: every x local assigned in the loop body is a
     * root, while the ref locals and the owner are not. */
    roots = bits_new(f.a, b->nlocals);
    facts_loop_invalidated(facts, bhead, roots);
    CHECK_EQ_INT(bits_count(roots), NX);
    CHECK(bits_test(roots, xs[0]));
    CHECK(bits_test(roots, xs[NX - 1]));
    CHECK(!bits_test(roots, rs[0]));
    CHECK(!bits_test(roots, o));

    elapsed = now_sec() - t0;
    /* Generous bound under ASan/UBSan (spec target: < 2 s without
     * sanitizers); guards against accidental quadratic growth. */
    CHECK(elapsed < 15.0);

    free(own.entry);
    free(own.move_site);
    diags_free(d);
    srcmap_free(sm);
    HB_free(&f);
}

int main(void) {
    test_stress_body();
    TEST_MAIN_END();
}
