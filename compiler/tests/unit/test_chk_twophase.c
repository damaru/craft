/* M5e e31 unit checks: two-phase borrows (src/check/conflict.c, access.c,
 * loanscope.c; spec/borrow-checker.md §10.4, Q81, §10.12):
 *   - reserve and activate: reserved loan checked as Shared at formation and
 *     as an exclusive borrow at the call terminator;
 *   - a shared borrow argument live at activation conflicts (v.push(&v[0])),
 *     while v.push(v.len) is accepted;
 *   - an immediate (written `^x`) borrow is active at once and stays active;
 *   - a reserved loan that is never activated stays Shared-like and never
 *     becomes active. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "check/check.h"
#include "check/region.h"
#include "check/regvars.h"
#include "sir/bits.h"
#include "sir/intrin.h"

typedef struct AFx {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    FileId fa;
    uint32_t next_off;
} AFx;

static void fxa_init(AFx *t) {
    static const char *txt =
        "0123456789\n0123456789\n0123456789\n0123456789\n"
        "0123456789\n0123456789\n0123456789\n0123456789\n";

    memset(t, 0, sizeof *t);
    HB_init(&t->f);
    t->sm = srcmap_new();
    t->fa = srcmap_add(t->sm, "a.craft", txt, strlen(txt));
    t->f.at.file = t->fa;
    t->f.at.off = 0;
    t->d = diags_new(t->sm);
    HB_cx(&t->f, &t->cx, t->d);
    t->next_off = 2;
}

static void fxa_free(AFx *t) {
    diags_free(t->d);
    srcmap_free(t->sm);
    HB_free(&t->f);
}

static void st_pos(AFx *t, SirStmt *s) {
    s->org.pos.file = t->fa;
    s->org.pos.off = t->next_off;
    t->next_off += 2;
    if (t->next_off > 100)
        t->next_off = 2;
}

static void term_pos(AFx *t, SirTerm *tm) {
    tm->org.pos.file = t->fa;
    tm->org.pos.off = t->next_off;
    t->next_off += 2;
    if (t->next_off > 100)
        t->next_off = 2;
}

static char *diag_text(AFx *t) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    diags_print(t->d, m, false);
    fclose(m);
    return buf;
}

static SirTy ref_slot_ty(Hb *f, const char *name) {
    SirTy t = HB_ty_named(f, STK_REF, name);
    SirSlot sl = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);

    HB_set_slots(f, t, &sl, 1, NULL);
    return t;
}

/* Run conflict_run with the given loans in scope/active at block 0 entry and
 * a zeroed region table (no region filtering).  The loan-flow transfer still
 * creates the loans formed by RV_REF statements and activates those listed in
 * a call's `activate[]`. */
static int run_flow(AFx *t, SirBody *b, const SirLoan *scope, uint32_t nscope,
                    const SirLoan *active, uint32_t nact) {
    LoanFlow lf;
    RegionCx rcx;
    Bits *ins, *act;
    uint32_t i;

    ins = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *ins);
    act = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *act);
    for (i = 0; i < b->nblocks; i++) {
        ins[i] = *bits_new(t->f.a, b->nloans);
        act[i] = *bits_new(t->f.a, b->nloans);
    }
    for (i = 0; i < nscope; i++)
        bits_set(&ins[0], scope[i]);
    for (i = 0; i < nact; i++)
        bits_set(&act[0], active[i]);
    memset(&lf, 0, sizeof lf);
    lf.in_scope_entry = ins;
    lf.active_entry = act;
    memset(&rcx, 0, sizeof rcx);
    return conflict_run(&t->cx, b, &rcx, &lf);
}

static int run_regions(AFx *t, SirBody *b, RegionCx *rcx, LoanFlow *lf) {
    memset(rcx, 0, sizeof *rcx);
    memset(lf, 0, sizeof *lf);
    return regions_run(&t->cx, b, rcx, lf);
}

/* ---- reserve and activate ---- */

static void test_reserve_activate_ok(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, y, r;
    SirBlock b0, b1;
    SirLoan l;
    SirLoan act[1];
    SirTerm tm;
    SirStmt s;
    int rc;

    /* Reserved where formed, activated at the terminator: accepted. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserve_activate");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    act[0] = l;
    tm = HB_intrin_call(&t.f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                        act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    /* Same body through regions_run: reserve is the RV_REF point, activate
     * is the call terminator, and the loan is active at the successor. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserve_activate_points");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    act[0] = l;
    tm = HB_intrin_call(&t.f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                        act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    {
        RegionCx rcx;
        LoanFlow lf;

        CHECK_EQ_INT(run_regions(&t, b, &rcx, &lf), 0);
        CHECK_EQ_INT(b->loans[l].reserve, b->blocks[b0].first);
        CHECK_EQ_INT(b->loans[l].activate,
                     b->blocks[b0].first + b->blocks[b0].nstmt);
        CHECK(bits_test(&lf.in_scope_entry[b1], l));
        CHECK(bits_test(&lf.active_entry[b1], l));
    }
    fxa_free(&t);
}

/* ---- formation rules for a reserved loan ---- */

static void test_reservation_formation(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, r;
    SirBlock b0;
    SirLoan lshare, lmut, l2p;
    SirStmt s;
    SirTerm tm;
    int rc;

    /* A live Shared loan does not block a reserved loan's formation. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserve_with_shared");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    lshare = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                     HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, &lshare, 1, &lshare, 1);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    /* A live Mut loan blocks the reserved loan's formation (E001). */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserve_with_mut");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    lmut = HB_loan(&t.f, b, SB_MUT, LV_USER, false,
                   HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, &lmut, 1, &lmut, 1);
    CHECK_EQ_INT(rc, 1);
    {
        char *txt = diag_text(&t);

        CHECK(txt && strstr(txt, "E001") != NULL);
        free(txt);
    }
    fxa_free(&t);
}

/* ---- activation checks ---- */

static void test_activation_conflicts(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, s, r;
    SirBlock b0, b1;
    SirLoan lshare, l2p;
    SirLoan act[1];
    SirStmt st;
    SirTerm tm;
    int rc;

    /* Activation conflicts with a shared loan live at the call. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "activate_vs_shared");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    s = HB_local(&t.f, b, ref_ty, "s", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    lshare = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                     HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, s),
                      HB_rv_ref(&t.f, ref_ty, SB_SHARED,
                                HB_place(&t.f, b, x), lshare), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    act[0] = l2p;
    tm = HB_intrin_call(&t.f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                        act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 1);
    {
        char *txt = diag_text(&t);

        CHECK(txt && strstr(txt, "E001") != NULL);
        free(txt);
    }
    fxa_free(&t);

    /* The same reservation without activation is accepted. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserve_only_shared");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    s = HB_local(&t.f, b, ref_ty, "s", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    lshare = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                     HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, s),
                      HB_rv_ref(&t.f, ref_ty, SB_SHARED,
                                HB_place(&t.f, b, x), lshare), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);
}

/* ---- shared argument at activation and v.push(v.len) ---- */

static void test_shared_arg_at_activation(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, s, r, out;
    SirBlock b0, b1;
    SirLoan lshare, l2p;
    SirLoan act[1];
    SirOperand args[2];
    SirStmt st;
    SirTerm tm;
    int rc;

    /* v.push(&v[0]): a shared borrow argument is live at the call, so the
     * activation of the reserved receiver borrow conflicts. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "push_shared_arg");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    s = HB_local(&t.f, b, ref_ty, "s", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    out = HB_local(&t.f, b, t.f.t_i32, "out", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    lshare = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                     HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, s),
                      HB_rv_ref(&t.f, ref_ty, SB_SHARED,
                                HB_place(&t.f, b, x), lshare), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    args[0] = HB_op_copy(&t.f, b, r);
    args[1] = HB_op_copy(&t.f, b, s);
    act[0] = l2p;
    tm = HB_intrin_call(&t.f, IN_TASK_START, args, 2,
                        HB_place(&t.f, b, out), b1, act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 1);
    {
        char *txt = diag_text(&t);

        CHECK(txt && strstr(txt, "E001") != NULL);
        free(txt);
    }
    fxa_free(&t);

    /* v.push(v.len): a read argument against the still-reserved loan is
     * allowed, and activation has no other conflicting loan. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "push_read_arg");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    out = HB_local(&t.f, b, t.f.t_i32, "out", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    args[0] = HB_op_copy(&t.f, b, r);
    args[1] = HB_op_copy(&t.f, b, x);
    act[0] = l2p;
    tm = HB_intrin_call(&t.f, IN_TASK_START, args, 2,
                        HB_place(&t.f, b, out), b1, act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);
}

/* ---- immediate activation ---- */

static void test_immediate_activation(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, y, r;
    SirBlock b0, b1;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    int rc;

    /* A written `^x` loan is active at once: a later read conflicts. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "immediate_conflict");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, x)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 1);
    fxa_free(&t);

    /* Loan points and active bits: reserve and activate are both the RV_REF
     * statement, and the active bit propagates to the next block. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "immediate_points");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_goto(&t.f, b1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    {
        RegionCx rcx;
        LoanFlow lf;

        CHECK_EQ_INT(run_regions(&t, b, &rcx, &lf), 0);
        CHECK_EQ_INT(b->loans[l].reserve, b->blocks[b0].first);
        CHECK_EQ_INT(b->loans[l].activate, b->blocks[b0].first);
        CHECK(bits_test(&lf.in_scope_entry[b1], l));
        CHECK(bits_test(&lf.active_entry[b1], l));
    }
    fxa_free(&t);
}

/* ---- a reservation that is never activated ---- */

static void test_never_activated(void) {
    AFx t;
    SirBody *b;
    SirTy ref_ty;
    SirLocal x, y, r;
    SirBlock b0, b1;
    SirLoan l;
    SirStmt s;
    SirTerm tm;
    int rc;

    /* Reserved and never activated: read allowed (Shared-like), write
     * conflicts (a reserved loan still forbids a write to its place). */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserved_read");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, x)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserved_write");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, x),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_finish(b);
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 1);
    {
        char *txt = diag_text(&t);

        CHECK(txt && strstr(txt, "E001") != NULL);
        free(txt);
    }
    fxa_free(&t);

    /* Never activated: activate stays SIR_NONE and the active bit is never
     * set, even though the reservation stays in scope. */
    fxa_init(&t);
    ref_ty = ref_slot_ty(&t.f, "ref");
    b = HB_body(&t.f, "reserved_points");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, ref_ty, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, ref_ty, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_goto(&t.f, b1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_copy(&t.f, b, r)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    {
        RegionCx rcx;
        LoanFlow lf;

        CHECK_EQ_INT(run_regions(&t, b, &rcx, &lf), 0);
        CHECK_EQ_INT(b->loans[l].reserve, b->blocks[b0].first);
        CHECK_EQ_INT(b->loans[l].activate, SIR_NONE);
        CHECK(bits_test(&lf.in_scope_entry[b1], l));
        CHECK(!bits_test(&lf.active_entry[b1], l));
    }
    fxa_free(&t);
}

int main(void) {
    test_reserve_activate_ok();
    test_reservation_formation();
    test_activation_conflicts();
    test_shared_arg_at_activation();
    test_immediate_activation();
    test_never_activated();
    TEST_MAIN_END();
}
