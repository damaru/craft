/* M5c c21 unit checks: loans in scope (src/check/loanscope.c), with the
 * liveness/region values built by liveness.c + liveregions.c.  Covers the
 * accepted reassignment example, escape across a loop back-edge, kill on a
 * deref-prefix assignment, and two-phase/immediate activation bitsets. */

#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "arena.h"
#include "check/liveness.h"
#include "check/region.h"
#include "sir/bits.h"
#include "sir/intrin.h"
#include "sir/sir.h"

static SirTy slot_ty(Hb *f, const char *name, SirTyKind kind,
                     const uint8_t *dropmask, uint32_t n) {
    SirTy t = HB_ty_named(f, kind, name);
    SirSlot *slots = n ? (SirSlot *)arena_alloc(f->a, (size_t)n * sizeof *slots)
                       : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        slots[i] = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);
    HB_set_slots(f, t, slots, n, dropmask);
    return t;
}

static void rcx_init(Hb *f, RegionCx *rcx, SirBody *b, uint32_t nvars) {
    uint32_t i;

    memset(rcx, 0, sizeof *rcx);
    rcx->body = b;
    rcx->nvars = nvars;
    rcx->nuniv = 0;
    rcx->nelem = b->npoints;
    rcx->val = (Bits *)arena_alloc(f->a,
                                   (size_t)(nvars ? nvars : 1u) * sizeof *rcx->val);
    for (i = 0; i < nvars; i++)
        rcx->val[i] = *bits_new(f->a, b->npoints);
}

static void wire_slot(Hb *f, RegionCx *rcx, SirLocal local, uint32_t var0) {
    SirBody *b = rcx->body;

    if (!rcx->local_var0) {
        rcx->local_var0 = (uint32_t *)arena_alloc(f->a, (size_t)b->nlocals * sizeof(uint32_t));
        rcx->local_nslots = (uint32_t *)arena_alloc(f->a, (size_t)b->nlocals * sizeof(uint32_t));
    }
    if (local < b->nlocals) {
        rcx->local_nslots[local] = 1;
        rcx->local_var0[local] = var0;
    }
}


/* Build liveness, region values and loan flow for BODY with local R wired
 * to region variable 1. */
static void run_flow(Hb *f, SirBody *body, SirLocal r, RegionCx *rcx,
                     LoanFlow *lf) {
    Live *lv;

    rcx_init(f, rcx, body, 2);
    wire_slot(f, rcx, r, 1);
    lv = live_compute(body);
    CHECK(lv != NULL);
    regions_liveness(rcx, lv);
    memset(lf, 0, sizeof *lf);
    loanflow_compute(rcx, lf);
    CHECK(lf->in_scope_entry != NULL);
    CHECK(lf->active_entry != NULL);
}

static void test_accepted_reassignment(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, bl, r, out;
    SirBlock b0;
    SirLoan l0, l1;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "accept");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    bl = HB_local(&f, body, f.t_i32, "b", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, HB_place(&f, body, a));
    l1 = HB_loan(&f, body, SB_SHARED, LV_USER, false, HB_place(&f, body, bl));
    /* r = &a; use(r); r = &b; ^a; use(r). */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, bl), l1), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, a)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (!lf.in_scope_entry) {
        HB_free(&f);
        return;
    }
    /* r is live at P1, P3 and P4; the reassignment at P2 kills it. */
    CHECK(bits_test(&rcx.val[1], 1));
    CHECK(bits_test(&rcx.val[1], 3));
    CHECK(bits_test(&rcx.val[1], 4));
    CHECK(!bits_test(&rcx.val[1], 2));
    CHECK_EQ_INT(body->loans[l0].reserve, 0);
    CHECK_EQ_INT(body->loans[l0].activate, 0);
    CHECK_EQ_INT(body->loans[l1].reserve, 2);
    CHECK_EQ_INT(body->loans[l1].activate, 2);
    CHECK(!loan_in_scope(&rcx, &lf, l0, 0));
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 2));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 3));    /* ^a is accepted */
    CHECK(!loan_in_scope(&rcx, &lf, l0, 4));
    CHECK(loan_in_scope(&rcx, &lf, l1, 3));
    CHECK(loan_in_scope(&rcx, &lf, l1, 4));
    CHECK(!loan_in_scope(&rcx, &lf, l1, 1));
    HB_free(&f);
}

static void test_escape_across_backedge(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0, b1, b2;
    SirCase cs[1];
    SirLoan l0;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "escape");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    cs[0].value = 0;
    cs[0].target = b1;
    HB_term(body, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b2,
                                SW_WHILE, SIR_NONE, SIR_NONE, SIR_NONE));
    HB_term(body, b2, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (!lf.in_scope_entry) {
        HB_free(&f);
        return;
    }
    CHECK(bits_test(&lf.in_scope_entry[b0], l0) == false);
    CHECK(bits_test(&lf.in_scope_entry[b1], l0));
    CHECK(!bits_test(&lf.in_scope_entry[b2], l0));
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));
    CHECK(loan_in_scope(&rcx, &lf, l0, 2));
    CHECK(loan_in_scope(&rcx, &lf, l0, 3));     /* back-edge still carries it */
    CHECK(!loan_in_scope(&rcx, &lf, l0, 4));    /* dead after the loop exit */
    HB_free(&f);
}

static void test_region_reachability_without_reassign(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0;
    SirLoan l0;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "reach");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, HB_place(&f, body, a));
    /* P0: r = &a; P1: out = r; P2: out = a; P3: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, a)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (!lf.in_scope_entry) {
        HB_free(&f);
        return;
    }
    /* r is not live after its last use, so the loan ends there even with no
       reassignment. */
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 2));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 3));
    HB_free(&f);
}

static void test_kill_on_deref_prefix(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty, mut_ty;
    SirLocal p, r, out;
    SirPlace star;
    SirBlock b0;
    SirLoan l0;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    mut_ty = slot_ty(&f, "mut", STK_MUT, NULL, 1);
    body = HB_body(&f, "kill");
    p = HB_local(&f, body, mut_ty, "p", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    star = HB_deref(&f, body, HB_place(&f, body, p), f.t_i32);
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, star);
    /* P0: r = &*p; P1: out = r; P2: *p = 0; P3: out = r. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED, star, l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, star,
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (!lf.in_scope_entry) {
        HB_free(&f);
        return;
    }
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));
    CHECK(loan_in_scope(&rcx, &lf, l0, 2));    /* conflict site is still live */
    CHECK(!loan_in_scope(&rcx, &lf, l0, 3));   /* killed after *p = 0 */
    CHECK(!loan_in_scope(&rcx, &lf, l0, 4));
    HB_free(&f);
}

static void test_kill_nested_prefix_and_nonprefix(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty, mut_ty;
    SirLocal p, r, out;
    SirPlace star, field;
    SirBlock b0;
    SirLoan l0;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    mut_ty = slot_ty(&f, "mut", STK_MUT, NULL, 1);

    /* A loan on *p.f is killed by assigning *p (a deref-bearing prefix). */
    body = HB_body(&f, "kill_nested");
    p = HB_local(&f, body, mut_ty, "p", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    star = HB_deref(&f, body, HB_place(&f, body, p), mut_ty);
    field = HB_field(&f, body, star, 0, f.t_i32);
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, field);
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED, field, l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, star,
                                   HB_rv_use(&f, mut_ty, HB_op_const(mut_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (lf.in_scope_entry) {
        CHECK(loan_in_scope(&rcx, &lf, l0, 2));
        CHECK(!loan_in_scope(&rcx, &lf, l0, 3));
    }

    /* Assigning the base pointer p whole is not a deref prefix: the loan
       survives. */
    body = HB_body(&f, "keep_base");
    p = HB_local(&f, body, mut_ty, "p", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    star = HB_deref(&f, body, HB_place(&f, body, p), f.t_i32);
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, star);
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED, star, l0), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, p),
                                   HB_rv_use(&f, mut_ty, HB_op_const(mut_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (lf.in_scope_entry) {
        CHECK(loan_in_scope(&rcx, &lf, l0, 2));
        CHECK(loan_in_scope(&rcx, &lf, l0, 3));
    }
    HB_free(&f);
}

static void test_activation(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0, b1;
    SirLoan l0;
    SirLoan act[1];
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "twophase");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_MUT_2PHASE, LV_RECV, true,
                 HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_MUT_2PHASE,
                                             HB_place(&f, body, a), l0), 0));
    act[0] = l0;
    HB_term(body, b0, HB_intrin_call(&f, IN_TASK_START, NULL, 0, HB_no_place(),
                                     b1, act, 1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b1, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (!lf.in_scope_entry || !lf.active_entry) {
        HB_free(&f);
        return;
    }
    CHECK_EQ_INT(body->loans[l0].reserve, 0);
    CHECK_EQ_INT(body->loans[l0].activate, 1);
    CHECK(!bits_test(&lf.active_entry[b0], l0));
    CHECK(bits_test(&lf.in_scope_entry[b1], l0));
    CHECK(bits_test(&lf.active_entry[b1], l0));
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));    /* reserved at the call point */
    CHECK(loan_in_scope(&rcx, &lf, l0, 2));    /* active in the successor */

    /* An immediate (non-two-phase) loan is already active in the successor
       and its activation point is its creation point. */
    body = HB_body(&f, "immediate");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_SHARED, LV_USER, false, HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b1, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (lf.in_scope_entry && lf.active_entry) {
        CHECK_EQ_INT(body->loans[l0].reserve, 0);
        CHECK_EQ_INT(body->loans[l0].activate, 0);
        CHECK(bits_test(&lf.in_scope_entry[b1], l0));
        CHECK(bits_test(&lf.active_entry[b1], l0));
        CHECK(!bits_test(&lf.active_entry[b0], l0));
    }

    /* A reserved loan never activated stays active=false. */
    body = HB_body(&f, "reserved");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_MUT_2PHASE, LV_RECV, true,
                 HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_MUT_2PHASE,
                                             HB_place(&f, body, a), l0), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b1, HB_return(&f));
    HB_finish(body);

    run_flow(&f, body, r, &rcx, &lf);
    if (lf.in_scope_entry && lf.active_entry) {
        CHECK_EQ_INT(body->loans[l0].reserve, 0);
        CHECK_EQ_INT(body->loans[l0].activate, SIR_NONE);
        CHECK(bits_test(&lf.in_scope_entry[b1], l0));
        CHECK(!bits_test(&lf.active_entry[b1], l0));
    }
    HB_free(&f);
}

int main(void) {
    test_accepted_reassignment();
    test_escape_across_backedge();
    test_region_reachability_without_reassign();
    test_kill_on_deref_prefix();
    test_kill_nested_prefix_and_nonprefix();
    test_activation();
    TEST_MAIN_END();
}
