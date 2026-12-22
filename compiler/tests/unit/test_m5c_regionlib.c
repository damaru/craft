#define _POSIX_C_SOURCE 200809L
/* Unit checks for the M5c region-library pieces c19-c22:
 * backward liveness (loops, defs kill, drop-live), liveness constraints
 * into region values, loans-in-scope (argument-style kill by region on
 * reassignment, escape across a back-edge, kill on deref-prefix assignment,
 * two-phase activation) and the location-insensitive region explanation. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "base/codes.h"
#include "check/liveness.h"
#include "check/region.h"

/* ---- shared fixtures ---- */

static SirTy slot_ty(Hb *f, const char *name, SirTyKind kind,
                     const uint8_t *vars, const uint8_t *dropmask, uint32_t n) {
    SirTy t = HB_ty_named(f, kind, name);
    SirSlot *slots = n ? (SirSlot *)arena_alloc(f->a, (size_t)n * sizeof *slots)
                       : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        slots[i] = HB_slot((uint8_t)SRK_ELIDED, vars ? vars[i] : (uint8_t)SV_CO, 0);
    HB_set_slots(f, t, slots, n, dropmask);
    return t;
}

static void bits_init(RegionCx *rcx, Hb *f, SirBody *b, uint32_t nvars) {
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

static void wire_slots(Hb *f, RegionCx *rcx, SirLocal local, uint32_t nslots,
                       uint32_t var0) {
    SirBody *b = rcx->body;

    if (!rcx->local_var0) {
        rcx->local_var0 = (uint32_t *)arena_alloc(f->a, (size_t)b->nlocals * sizeof(uint32_t));
        rcx->local_nslots = (uint32_t *)arena_alloc(f->a, (size_t)b->nlocals * sizeof(uint32_t));
    }
    if (local < b->nlocals) {
        rcx->local_nslots[local] = nslots;
        rcx->local_var0[local] = var0;
    }
}

/* ---- c19: liveness ---- */

static void test_liveness_defs_kill(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0;
    Live *lv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "defs");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: r = const; P1: y = copy r; P2: r = const; P3: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        CHECK_EQ_INT(lv->npoints, 4);
        CHECK(!live_use_at(lv, 0, r));      /* definition kills */
        CHECK(live_use_at(lv, 1, r));       /* used here */
        CHECK(!live_use_at(lv, 2, r));      /* reassigned here */
        CHECK(!live_use_at(lv, 3, r));
        CHECK(!live_use_in(lv, b0, r));
        CHECK(!live_use_out(lv, b0, r));
        CHECK(!live_use_at(lv, 1, y));
        CHECK_EQ_INT(bits_count(live_pt_use_set(lv, 1)), 1);
    }
    HB_free(&f);
}

static void test_liveness_drop_live(void) {
    Hb f;
    SirBody *body;
    SirTy guard_ty;
    uint8_t dmask[2] = { 1, 0 };
    SirLocal x, y;
    SirBlock b0;
    Live *lv;

    HB_init(&f);
    guard_ty = slot_ty(&f, "Guard", STK_STRUCT, NULL, dmask, 2);
    body = HB_body(&f, "drop_live");
    x = HB_local(&f, body, guard_ty, "x", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: x = const; P1: y = copy x; P2: drop x; P3: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, x),
                                   HB_rv_use(&f, guard_ty, HB_op_const(guard_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, x)), 0));
    HB_stmt(body, b0, HB_st_drop(&f, HB_place(&f, body, x), DROP_SCOPE, 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        CHECK(!live_use_at(lv, 0, x));      /* defined at P0 */
        CHECK(live_use_at(lv, 1, x));       /* read at P1 */
        CHECK(!live_use_at(lv, 2, x));      /* a drop is not a value use */
        CHECK(!live_use_at(lv, 3, x));
        CHECK(!live_drop_at(lv, 0, x));     /* definition kills drop-liveness */
        CHECK(live_drop_at(lv, 1, x));      /* dropped later */
        CHECK(live_drop_at(lv, 2, x));      /* drop point itself */
        CHECK(!live_drop_at(lv, 3, x));
        CHECK(!live_drop_in(lv, b0, x));
        CHECK(!live_drop_out(lv, b0, x));
    }
    HB_free(&f);
}

static void test_liveness_loop_backedge(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0, b1, b2;
    SirCase cs[1];
    Live *lv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "loop");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    body->entry = b0;
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    cs[0].value = 0;
    cs[0].target = b1;
    HB_term(body, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b2,
                                SW_WHILE, SIR_NONE, SIR_NONE, SIR_NONE));
    HB_term(body, b2, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        /* Points: B0 P0,P1; B1 P2,P3; B2 P4. */
        CHECK(!live_use_at(lv, 0, r));      /* entry: defined at P0 */
        CHECK(live_use_at(lv, 1, r));       /* flows into the loop */
        CHECK(live_use_at(lv, 2, r));       /* used in the body */
        CHECK(live_use_at(lv, 3, r));       /* back-edge carries it */
        CHECK(!live_use_in(lv, b0, r));
        CHECK(live_use_out(lv, b0, r));
        CHECK(live_use_in(lv, b1, r));
        CHECK(live_use_out(lv, b1, r));
        CHECK(!live_use_in(lv, b2, r));
        CHECK(!live_use_at(lv, 4, r));
    }
    HB_free(&f);
}

/* ---- c20: regions_liveness ---- */

static void test_liveregions(void) {
    Hb f;
    SirBody *body;
    SirTy tr, tr2, ref_ty;
    uint8_t dm_tr[2] = { 1, 0 };
    uint8_t dm_tr2[2] = { 0, 1 };
    uint8_t dm_ref[1] = { 0 };
    SirLocal x, w, y;
    SirBlock b0;
    Live *lv;
    RegionCx rcx;

    HB_init(&f);
    tr = slot_ty(&f, "Tr", STK_STRUCT, NULL, dm_tr, 2);
    tr2 = slot_ty(&f, "Tr2", STK_STRUCT, NULL, dm_tr2, 2);
    ref_ty = slot_ty(&f, "Ref", STK_REF, NULL, dm_ref, 1);
    body = HB_body(&f, "liveregions");
    x = HB_local(&f, body, tr, "x", LF_VAR);
    w = HB_local(&f, body, tr2, "w", LF_VAR);
    y = HB_local(&f, body, ref_ty, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: x = const; P1: w = const; P2: y = copy x; P3: drop x;
       P4: drop w; P5: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, x),
                                   HB_rv_use(&f, tr, HB_op_const(tr)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, w),
                                   HB_rv_use(&f, tr2, HB_op_const(tr2)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, ref_ty, HB_op_copy(&f, body, x)), 0));
    HB_stmt(body, b0, HB_st_drop(&f, HB_place(&f, body, x), DROP_SCOPE, 0));
    HB_stmt(body, b0, HB_st_drop(&f, HB_place(&f, body, w), DROP_SCOPE, 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    bits_init(&rcx, &f, body, 6ul);
    wire_slots(&f, &rcx, x, 2, 1);      /* vars 1,2 */
    wire_slots(&f, &rcx, w, 2, 3);      /* vars 3,4 */
    wire_slots(&f, &rcx, y, 1, 5);      /* var 5 */
    regions_liveness(&rcx, lv);
    if (lv) {
        /* x use-live at P1,P2 -> all slots; drop-live at P3 only slot 0. */
        CHECK(bits_test(&rcx.val[1], 1));
        CHECK(bits_test(&rcx.val[1], 2));
        CHECK(bits_test(&rcx.val[1], 3));
        CHECK(!bits_test(&rcx.val[1], 0));
        CHECK(!bits_test(&rcx.val[1], 4));
        CHECK(bits_test(&rcx.val[2], 1));
        CHECK(bits_test(&rcx.val[2], 2));
        CHECK(!bits_test(&rcx.val[2], 3));
        /* w is only drop-live at P2,P3,P4 -> only drop slot 1. */
        CHECK(!bits_test(&rcx.val[3], 2));
        CHECK(!bits_test(&rcx.val[3], 3));
        CHECK(!bits_test(&rcx.val[3], 4));
        CHECK(bits_test(&rcx.val[4], 2));
        CHECK(bits_test(&rcx.val[4], 3));
        CHECK(bits_test(&rcx.val[4], 4));
        CHECK(!bits_test(&rcx.val[4], 1));
        /* y is never used or dropped. */
        CHECK_EQ_INT(bits_count(&rcx.val[5]), 0);
    }
    HB_free(&f);
}

static void test_liveregions_named_and_static(void) {
    Hb f;
    SirBody *body;
    SirTy t;
    SirSlot sl[2];
    uint8_t dm[2] = { 1, 1 };
    SirLocal x, y;
    SirBlock b0;
    Live *lv;
    RegionCx rcx;

    HB_init(&f);
    t = HB_ty_named(&f, STK_REF, "NamedRef");
    sl[0] = HB_slot((uint8_t)SRK_STATIC, (uint8_t)SV_CO, 0);
    sl[1] = HB_slot((uint8_t)SRK_PARAM, (uint8_t)SV_CO, 0);
    HB_set_slots(&f, t, sl, 2, dm);
    body = HB_body(&f, "named");
    x = HB_local(&f, body, t, "x", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: x = const; P1: y = copy x; P2: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, x),
                                   HB_rv_use(&f, t, HB_op_const(t)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, x)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 3);
    rcx.nuniv = 1;                      /* universal var 1 is lifetime `a` */
    wire_slots(&f, &rcx, x, 2, 2);      /* allocated slot chunk 2..3 unused here */
    /* local slots map static -> var 0 and the named slot -> universal 1. */
    if (lv) {
        regions_liveness(&rcx, lv);
        CHECK(bits_test(&rcx.val[0], 1));
        CHECK(bits_test(&rcx.val[1], 1));
        CHECK(!bits_test(&rcx.val[2], 1));
    }
    HB_free(&f);
}

/* ---- c21: loans in scope ---- */

static SirLoan add_loan(Hb *f, SirBody *body, SirBorrowKind kind,
                        bool two_phase, SirPlace place) {
    return HB_loan(f, body, kind, LV_USER, two_phase, place);
}

static void test_loanflow_reassignment_region(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, bl, r, out;
    SirBlock b0;
    SirLoan l0, l1;
    Live *lv;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "accept");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    bl = HB_local(&f, body, f.t_i32, "b", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    l0 = add_loan(&f, body, SB_SHARED, false, HB_place(&f, body, a));
    l1 = add_loan(&f, body, SB_SHARED, false, HB_place(&f, body, bl));
    /* P0: r = &a; P1: out = r; P2: r = &b; P3: out = a (^a); P4: out = r. */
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

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 2);
    wire_slots(&f, &rcx, r, 1, 1);
    regions_liveness(&rcx, lv);
    /* r is live at P1, P3, P4; P2 (the reassignment) kills it. */
    CHECK(bits_test(&rcx.val[1], 1));
    CHECK(bits_test(&rcx.val[1], 3));
    CHECK(bits_test(&rcx.val[1], 4));
    CHECK(!bits_test(&rcx.val[1], 0));
    CHECK(!bits_test(&rcx.val[1], 2));

    memset(&lf, 0, sizeof lf);
    loanflow_compute(&rcx, &lf);
    CHECK(lf.in_scope_entry != NULL);
    CHECK(lf.active_entry != NULL);
    if (!lf.in_scope_entry) {
        HB_free(&f);
        return;
    }
    CHECK_EQ_INT(body->loans[l0].reserve, 0);
    CHECK_EQ_INT(body->loans[l0].activate, 0);
    CHECK_EQ_INT(body->loans[l1].reserve, 2);
    CHECK_EQ_INT(body->loans[l1].activate, 2);
    /* l0 lives at the first use, is dead after the reassignment, and so is
     * not live at `^a` (P3) or at the last use (P4).  l1 is live there. */
    CHECK(!loan_in_scope(&rcx, &lf, l0, 0));
    CHECK(loan_in_scope(&rcx, &lf, l0, 1));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 2));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 3));
    CHECK(!loan_in_scope(&rcx, &lf, l0, 4));
    CHECK(loan_in_scope(&rcx, &lf, l1, 3));
    CHECK(loan_in_scope(&rcx, &lf, l1, 4));
    CHECK(!loan_in_scope(&rcx, &lf, l1, 1));
    HB_free(&f);
}

static void test_loanflow_escape_backedge(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0, b1, b2;
    SirCase cs[1];
    SirLoan l0;
    Live *lv;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "escape");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    body->entry = b0;
    l0 = add_loan(&f, body, SB_SHARED, false, HB_place(&f, body, a));
    /* B0 P0: r=&a; P1: goto B1.  B1 P2: out=r; P3: switch back to B1 / exit. */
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

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 2);
    wire_slots(&f, &rcx, r, 1, 1);
    regions_liveness(&rcx, lv);
    CHECK(bits_test(&rcx.val[1], 1));   /* P1 flows into the loop */
    CHECK(bits_test(&rcx.val[1], 2));   /* body use */
    CHECK(bits_test(&rcx.val[1], 3));   /* back-edge terminator */

    memset(&lf, 0, sizeof lf);
    loanflow_compute(&rcx, &lf);
    CHECK(lf.in_scope_entry != NULL);
    if (lf.in_scope_entry) {
        CHECK(bits_test(&lf.in_scope_entry[b1], l0));
        CHECK(!bits_test(&lf.in_scope_entry[b2], l0));
        CHECK(loan_in_scope(&rcx, &lf, l0, 2));
        CHECK(loan_in_scope(&rcx, &lf, l0, 3));
        CHECK(!loan_in_scope(&rcx, &lf, l0, 4));
    }
    HB_free(&f);
}

static void test_loanflow_kill_deref_prefix(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty, mut_ty;
    SirLocal p, r, out;
    SirPlace star;
    SirBlock b0;
    SirLoan l0;
    Live *lv;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    mut_ty = slot_ty(&f, "mut", STK_MUT, NULL, NULL, 1);
    body = HB_body(&f, "kill");
    p = HB_local(&f, body, mut_ty, "p", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    star = HB_deref(&f, body, HB_place(&f, body, p), f.t_i32);
    l0 = add_loan(&f, body, SB_SHARED, false, star);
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

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 2);
    wire_slots(&f, &rcx, r, 1, 1);
    regions_liveness(&rcx, lv);
    CHECK(bits_test(&rcx.val[1], 1));
    CHECK(bits_test(&rcx.val[1], 2));
    CHECK(bits_test(&rcx.val[1], 3));

    memset(&lf, 0, sizeof lf);
    loanflow_compute(&rcx, &lf);
    CHECK(lf.in_scope_entry != NULL);
    if (lf.in_scope_entry) {
        CHECK(loan_in_scope(&rcx, &lf, l0, 1));
        CHECK(loan_in_scope(&rcx, &lf, l0, 2));   /* conflict site */
        CHECK(!loan_in_scope(&rcx, &lf, l0, 3));  /* killed by *p = ... */
        CHECK(!loan_in_scope(&rcx, &lf, l0, 4));
    }
    HB_free(&f);
}

static void test_loanflow_activation(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0, b1;
    SirLoan l0;
    SirLoan act[1];
    Live *lv;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "twophase");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    body->entry = b0;
    l0 = HB_loan(&f, body, SB_MUT_2PHASE, LV_RECV, true,
                 HB_place(&f, body, a));
    /* P0: r = reserved ^a; P1: call activates l0; P2: out = r; P3: return. */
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

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 2);
    wire_slots(&f, &rcx, r, 1, 1);
    regions_liveness(&rcx, lv);
    memset(&lf, 0, sizeof lf);
    loanflow_compute(&rcx, &lf);
    CHECK(lf.in_scope_entry != NULL && lf.active_entry != NULL);
    if (lf.in_scope_entry && lf.active_entry) {
        CHECK_EQ_INT(body->loans[l0].reserve, 0);
        CHECK_EQ_INT(body->loans[l0].activate, 1);
        CHECK(!bits_test(&lf.active_entry[b0], l0));
        CHECK(bits_test(&lf.in_scope_entry[b1], l0));
        CHECK(bits_test(&lf.active_entry[b1], l0));
        CHECK(loan_in_scope(&rcx, &lf, l0, 1));   /* reserved at the call */
        CHECK(loan_in_scope(&rcx, &lf, l0, 2));
    }
    HB_free(&f);
}

static void test_loanflow_immediate_active(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal a, r, out;
    SirBlock b0, b1;
    SirLoan l0;
    Live *lv;
    RegionCx rcx;
    LoanFlow lf;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "immediate");
    a = HB_local(&f, body, f.t_i32, "a", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    out = HB_local(&f, body, f.t_i32, "out", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    body->entry = b0;
    l0 = add_loan(&f, body, SB_SHARED, false, HB_place(&f, body, a));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_ref(&f, ref_ty, SB_SHARED,
                                             HB_place(&f, body, a), l0), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, out),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b1, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    bits_init(&rcx, &f, body, 2);
    wire_slots(&f, &rcx, r, 1, 1);
    regions_liveness(&rcx, lv);
    memset(&lf, 0, sizeof lf);
    loanflow_compute(&rcx, &lf);
    CHECK(lf.in_scope_entry != NULL && lf.active_entry != NULL);
    if (lf.in_scope_entry && lf.active_entry) {
        CHECK_EQ_INT(body->loans[l0].reserve, 0);
        CHECK_EQ_INT(body->loans[l0].activate, 0);
        CHECK(bits_test(&lf.in_scope_entry[b1], l0));
        CHECK(bits_test(&lf.active_entry[b1], l0));
    }
    HB_free(&f);
}

/* ---- c22: region explanation ---- */

static void test_region_explain_chain(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0;
    SirStmt s0, s1;
    RegionCx rcx;
    Outlives cons[2];
    SrcMap *sm;
    Diags *d;
    DiagId id;
    FileId fa;
    char *buf = NULL;
    size_t len = 0;
    FILE *m;

    HB_init(&f);
    sm = srcmap_new();
    {
        static const char *txt = "line1\nline2\nline3\nline4\nline5\nline6\nline7\nline8\nline9\nline10\n";
        fa = srcmap_add(sm, "a.craft", txt, strlen(txt));
    }
    f.at.file = fa;
    f.at.off = 0;
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, NULL, 1);
    body = HB_body(&f, "explain");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    s0 = HB_st_assign(&f, HB_place(&f, body, y),
                      HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0);
    s0.org.pos.file = fa;
    s0.org.pos.off = 6;
    s1 = HB_st_assign(&f, HB_place(&f, body, r),
                      HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0);
    s1.org.pos.file = fa;
    s1.org.pos.off = 18;
    HB_stmt(body, b0, s0);
    HB_stmt(body, b0, s1);
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    bits_init(&rcx, &f, body, 4);
    wire_slots(&f, &rcx, r, 1, 2);      /* var 2 is r's slot */
    bits_set(&rcx.val[2], 0);
    bits_set(&rcx.val[1], 0);
    bits_set(&rcx.val[3], 0);
    memset(cons, 0, sizeof cons);
    cons[0].longer = 1; cons[0].shorter = 2; cons[0].at = 0; cons[0].reason = RS_CALL;
    cons[1].longer = 3; cons[1].shorter = 1; cons[1].at = 1; cons[1].reason = RS_ASSIGN;
    rcx.cons.v = cons;
    rcx.cons.n = 2;
    rcx.cons.cap = 2;

    d = diags_new(sm);
    id = diag_add(d, SEV_ERROR, E_001, (Pos){ fa, 6 }, "borrow conflict");
    region_explain(&rcx, 3, 0, id, d);
    m = open_memstream(&buf, &len);
    diags_print(d, m, true);
    fclose(m);
    CHECK(buf != NULL && strstr(buf, "`r` is live here") != NULL);
    CHECK(buf != NULL && strstr(buf, "region r1 contains r2: the region flows into this call") != NULL);
    CHECK(buf != NULL && strstr(buf, "region r3 contains r1: the region flows through this assignment") != NULL);
    /* The seed note precedes the outward flow notes. */
    if (buf) {
        const char *a = strstr(buf, "`r` is live here");
        const char *b = strstr(buf, "region r3 contains r1");
        CHECK(a != NULL && b != NULL && a < b);
    }
    free(buf);

    diags_free(d);

    /* A direct seed emits one note and no flow step. */
    {
        Diags *d2 = diags_new(sm);
        DiagId id2 = diag_add(d2, SEV_ERROR, E_001, (Pos){ fa, 6 }, "direct");
        char *b2 = NULL;
        size_t l2 = 0;
        FILE *m2 = open_memstream(&b2, &l2);

        region_explain(&rcx, 2, 0, id2, d2);
        diags_print(d2, m2, true);
        fclose(m2);
        CHECK(b2 != NULL && strstr(b2, "contains") == NULL);
        CHECK(b2 != NULL && strstr(b2, "region r1") == NULL);
        free(b2);
        diags_free(d2);
    }
    /* An element not in the region emits nothing. */
    {
        Diags *d3 = diags_new(sm);
        DiagId id3 = diag_add(d3, SEV_ERROR, E_001, (Pos){ fa, 6 }, "absent");
        char *b3 = NULL;
        size_t l3 = 0;
        FILE *m3 = open_memstream(&b3, &l3);

        region_explain(&rcx, 3, 2, id3, d3);
        diags_print(d3, m3, true);
        fclose(m3);
        CHECK(b3 != NULL && strstr(b3, "contains") == NULL);
        free(b3);
        diags_free(d3);
    }
    srcmap_free(sm);
    HB_free(&f);
}

int main(void) {
    test_liveness_defs_kill();
    test_liveness_drop_live();
    test_liveness_loop_backedge();
    test_liveregions();
    test_liveregions_named_and_static();
    test_loanflow_reassignment_region();
    test_loanflow_escape_backedge();
    test_loanflow_kill_deref_prefix();
    test_loanflow_activation();
    test_loanflow_immediate_active();
    test_region_explain_chain();
    TEST_MAIN_END();
}
