/* Focused unit tests for the M5e access list, loan-conflict matrix and
 * special rules (src/check/access.c, conflict.c, conflict_rules.c).  Hand SIR
 * with a mock TyView, as in test_chk_loanscope.c; the region/loan flow is
 * supplied directly so the tests do not depend on regions_run. */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "check/access.h"
#include "check/check.h"

typedef struct AFx {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    FileId fa;
    uint32_t next_off;
} AFx;

static void fxa_init(AFx *t) {
    memset(t, 0, sizeof *t);
    HB_init(&t->f);
    t->sm = srcmap_new();
    {
        static const char *txt =
            "0123456789\n0123456789\n0123456789\n0123456789\n"
            "0123456789\n0123456789\n0123456789\n0123456789\n"
            "0123456789\n0123456789\n0123456789\n0123456789\n";
        t->fa = srcmap_add(t->sm, "a.craft", txt, strlen(txt));
    }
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

/* Run conflict_run with a LoanFlow whose block-0 entry has the given
 * in-scope/active loans. */
static int run_flow(AFx *t, SirBody *b, const SirLoan *scope,
                    uint32_t nscope, const SirLoan *active, uint32_t nact) {
    LoanFlow lf;
    Bits *ins, *act;
    RegionCx rcx;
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

/* ---- access list order and loan formation kinds ---- */

static void test_access_list(void) {
    AFx t;
    SirBody *b;
    SirLocal x, y, z, r;
    SirBlock b0;
    SirStmt s;
    AccessList list;
    SirLoan l;

    fxa_init(&t);
    b = HB_body(&t.f, "acc");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    z = HB_local(&t.f, b, t.f.t_i32, "z", LF_VAR);
    r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    memset(&list, 0, sizeof list);

    s = HB_st_assign(&t.f, HB_place(&t.f, b, z),
                     HB_rv_binary(&t.f, t.f.t_i32, 0,
                                  HB_op_copy(&t.f, b, x),
                                  HB_op_move(&t.f, b, y)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    access_stmt(b, &b->blocks[b0].stmt[0], false, &list);
    CHECK_EQ_INT(list.n, 3);
    if (list.n == 3) {
        CHECK_EQ_INT(list.v[0].action, ACC_READ);
        CHECK_EQ_INT(list.v[0].place.id, x);
        CHECK_EQ_INT(list.v[1].action, ACC_MOVE);
        CHECK_EQ_INT(list.v[1].place.id, y);
        CHECK_EQ_INT(list.v[2].action, ACC_WRITE);
        CHECK_EQ_INT(list.v[2].place.id, z);
    }
    access_list_free(&list);

    l = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_MUT_2PHASE,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    memset(&list, 0, sizeof list);
    access_stmt(b, &b->blocks[b0].stmt[1], false, &list);
    CHECK_EQ_INT(list.n, 2);
    if (list.n == 2) {
        CHECK_EQ_INT(list.v[0].action, ACC_BORROW_RESERVED);
        CHECK_EQ_INT(list.v[0].bor_kind, SB_MUT_2PHASE);
        CHECK_EQ_INT(list.v[0].loan, l);
        CHECK_EQ_INT(list.v[1].action, ACC_WRITE);
    }
    access_list_free(&list);
    CHECK(access_loan_two_phase(b, l));
    CHECK_EQ_STR(access_borrow_name(SB_MUT_2PHASE), "two-phase mutable");
    HB_term(b, b0, HB_return(&t.f));
    fxa_free(&t);
}

/* ---- the 6x2 matrix ---- */

typedef enum { MX_READ, MX_SHARED, MX_WRITE, MX_MUT, MX_MOVE, MX_FREE,
               MX_DROP } MatrixAct;

static int run_matrix_case(SirBorrowKind loan_kind, MatrixAct act,
                           bool active, SirLoan l_override, bool two_phase) {
    AFx t;
    SirBody *b;
    SirLocal x, y, r;
    SirBlock b0;
    SirStmt s;
    SirTerm tm;
    SirLoan l, lnew = SIR_NONE;
    SirOperand op;
    int rcx;

    fxa_init(&t);
    b = HB_body(&t.f, "matrix");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, loan_kind, two_phase ? LV_RECV : LV_USER,
                two_phase, HB_place(&t.f, b, x));
    (void)l_override;
    switch (act) {
    case MX_READ:
        s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                         HB_rv_use(&t.f, t.f.t_i32,
                                   HB_op_copy(&t.f, b, x)), 0);
        break;
    case MX_WRITE:
        s = HB_st_assign(&t.f, HB_place(&t.f, b, x),
                         HB_rv_use(&t.f, t.f.t_i32,
                                   HB_op_const(t.f.t_i32)), 0);
        break;
    case MX_MOVE:
        s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                         HB_rv_use(&t.f, t.f.t_i32,
                                   HB_op_move(&t.f, b, x)), 0);
        break;
    case MX_FREE:
        s = HB_st_free(&t.f, HB_place(&t.f, b, x), 0);
        break;
    case MX_DROP:
        s = HB_st_drop(&t.f, HB_place(&t.f, b, x), DROP_SCOPE, 0);
        break;
    case MX_SHARED:
    case MX_MUT:
        lnew = HB_loan(&t.f, b,
                       act == MX_SHARED ? SB_SHARED : SB_MUT,
                       LV_USER, false, HB_place(&t.f, b, x));
        s = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                         HB_rv_ref(&t.f, t.f.t_i32,
                                   act == MX_SHARED ? SB_SHARED : SB_MUT,
                                   HB_place(&t.f, b, x), lnew), 0);
        break;
    default:
        memset(&s, 0, sizeof s);
        break;
    }
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    (void)op;
    memset(&tm, 0, sizeof tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    rcx = run_flow(&t, b, &l, 1, active ? &l : NULL, active ? 1 : 0);
    fxa_free(&t);
    return rcx;
}

static void test_matrix(void) {
    /* Shared loan in scope: Read and Shared borrow allowed; the other four
     * actions conflict. */
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_READ, true, SIR_NONE, false), 0);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_SHARED, true, SIR_NONE, false), 0);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_WRITE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_MUT, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_MOVE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_FREE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_SHARED, MX_DROP, true, SIR_NONE, false), 1);

    /* Mut loan in scope: every action conflicts. */
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_READ, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_SHARED, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_WRITE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_MUT, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_MOVE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_FREE, true, SIR_NONE, false), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT, MX_DROP, true, SIR_NONE, false), 1);

    /* A reserved two-phase loan (not active yet) is treated as Shared. */
    CHECK_EQ_INT(run_matrix_case(SB_MUT_2PHASE, MX_READ, false, SIR_NONE, true), 0);
    CHECK_EQ_INT(run_matrix_case(SB_MUT_2PHASE, MX_WRITE, false, SIR_NONE, true), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT_2PHASE, MX_SHARED, false, SIR_NONE, true), 0);
    /* An activated two-phase loan is a Mut loan. */
    CHECK_EQ_INT(run_matrix_case(SB_MUT_2PHASE, MX_READ, true, SIR_NONE, true), 1);
    CHECK_EQ_INT(run_matrix_case(SB_MUT_2PHASE, MX_SHARED, true, SIR_NONE, true), 1);
}

/* ---- disjoint fields ---- */

static void test_disjoint_fields(void) {
    AFx t;
    SirBody *b;
    SirTy st;
    SirTy fields[2];
    SirTy ft1;
    SirLocal x, y;
    SirBlock b0;
    SirStmt s;
    SirPlace f0, f1;
    SirLoan l;

    fxa_init(&t);
    ft1 = t.f.t_i32;
    fields[0] = ft1;
    fields[1] = ft1;
    st = HB_struct(&t.f, fields, 2);
    b = HB_body(&t.f, "disjoint");
    x = HB_local(&t.f, b, st, "x", LF_VAR);
    y = HB_local(&t.f, b, ft1, "y", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    f0 = HB_field(&t.f, b, HB_place(&t.f, b, x), 0, st);
    f1 = HB_field(&t.f, b, HB_place(&t.f, b, x), 1, st);
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, f0);
    /* y = x.1 is disjoint from the loan on x.0: accepted. */
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, ft1, HB_op_place(f1, ft1, SO_COPY)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    /* A second body with a write to x.0 conflicts. */
    HB_term(b, b0, HB_return(&t.f));
    CHECK_EQ_INT(run_flow(&t, b, &l, 1, &l, 1), 0);
    fxa_free(&t);

    fxa_init(&t);
    ft1 = t.f.t_i32;
    fields[0] = ft1;
    fields[1] = ft1;
    st = HB_struct(&t.f, fields, 2);
    b = HB_body(&t.f, "overlap");
    x = HB_local(&t.f, b, st, "x", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    f0 = HB_field(&t.f, b, HB_place(&t.f, b, x), 0, st);
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, f0);
    s = HB_st_assign(&t.f, f0,
                     HB_rv_use(&t.f, ft1, HB_op_const(ft1)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    CHECK_EQ_INT(run_flow(&t, b, &l, 1, &l, 1), 1);
    fxa_free(&t);
}

/* ---- two-phase activation, self-exclusion and shared argument ---- */

static void test_two_phase_activation(void) {
    AFx t;
    SirBody *b;
    SirLocal x, r, s;
    SirBlock b0, b1;
    SirStmt st;
    SirTerm tm;
    SirLoan l2p, lsh;
    SirLoan act[1];
    int rc;

    /* Accepted: formation of the reserved loan, activation with no other
     * loan live. */
    fxa_init(&t);
    b = HB_body(&t.f, "twophase_ok");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, t.f.t_i32, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    act[0] = l2p;
    tm = HB_intrin_call(&t.f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                        act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_term(b, b1, HB_return(&t.f));
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    /* Activation checked against a live shared loan of the same place. */
    fxa_init(&t);
    b = HB_body(&t.f, "twophase_conflict");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    r = HB_local(&t.f, b, t.f.t_i32, "r", LF_VAR);
    s = HB_local(&t.f, b, t.f.t_i32, "s", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    lsh = HB_loan(&t.f, b, SB_SHARED, LV_USER, false,
                  HB_place(&t.f, b, x));
    l2p = HB_loan(&t.f, b, SB_MUT_2PHASE, LV_RECV, true,
                  HB_place(&t.f, b, x));
    st = HB_st_assign(&t.f, HB_place(&t.f, b, s),
                      HB_rv_ref(&t.f, t.f.t_i32, SB_SHARED,
                                HB_place(&t.f, b, x), lsh), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    st = HB_st_assign(&t.f, HB_place(&t.f, b, r),
                      HB_rv_ref(&t.f, t.f.t_i32, SB_MUT_2PHASE,
                                HB_place(&t.f, b, x), l2p), 0);
    st_pos(&t, &st);
    HB_stmt(b, b0, st);
    act[0] = l2p;
    tm = HB_intrin_call(&t.f, IN_TASK_START, NULL, 0, HB_no_place(), b1,
                        act, 1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    HB_term(b, b1, HB_return(&t.f));
    rc = run_flow(&t, b, NULL, 0, NULL, 0);
    CHECK_EQ_INT(rc, 1);
    {
        char *txt = diag_text(&t);

        CHECK(txt && strstr(txt, "E001") != NULL);
        free(txt);
    }
    fxa_free(&t);
}

/* ---- static rules ---- */

static void test_static_rules(void) {
    AFx t;
    SirBody *b;
    SirLocal r, c, g, m;
    SirBlock b0;
    SirStmt s;
    SirPlace dr;
    SirLoan l;
    int rc;
    char *txt;

    /* Write through a shared reference: E003. */
    fxa_init(&t);
    b = HB_body(&t.f, "through_ref");
    r = HB_local(&t.f, b, HB_ref(&t.f, t.f.t_i32), "r", LF_ARG);
    b0 = HB_block(b);
    b->entry = b0;
    dr = HB_deref(&t.f, b, HB_place(&t.f, b, r), t.f.t_i32);
    s = HB_st_assign(&t.f, dr,
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E003") != NULL);
    free(txt);
    fxa_free(&t);

    /* Exclusive borrow through a shared reference: E003. */
    fxa_init(&t);
    b = HB_body(&t.f, "excl_through_ref");
    r = HB_local(&t.f, b, HB_ref(&t.f, t.f.t_i32), "r", LF_ARG);
    m = HB_local(&t.f, b, HB_mut(&t.f, t.f.t_i32), "m", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    dr = HB_deref(&t.f, b, HB_place(&t.f, b, r), t.f.t_i32);
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, dr);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, m),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_MUT, dr, l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E003") != NULL);
    free(txt);
    fxa_free(&t);

    /* `const` write: initialisation is allowed, the later write is E001;
     * an exclusive borrow of a `const` place is E001. */
    fxa_init(&t);
    b = HB_body(&t.f, "const_write");
    c = HB_local(&t.f, b, t.f.t_i32, "c", 0);
    m = HB_local(&t.f, b, t.f.t_i32, "m", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    s = HB_st_storage(&t.f, c, true, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, c),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, c),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E001") != NULL);
    free(txt);
    fxa_free(&t);

    /* gc exclusive borrow in safe code: E001; inside `unsafe`: accepted. */
    fxa_init(&t);
    b = HB_body(&t.f, "gc_excl");
    g = HB_local(&t.f, b, HB_gc(&t.f, t.f.t_i32), "g", LF_ARG);
    m = HB_local(&t.f, b, HB_mut(&t.f, t.f.t_i32), "m", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, HB_place(&t.f, b, g));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, m),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_MUT,
                               HB_place(&t.f, b, g), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E001") != NULL);
    free(txt);
    fxa_free(&t);

    fxa_init(&t);
    b = HB_body(&t.f, "gc_excl_unsafe");
    g = HB_local(&t.f, b, HB_gc(&t.f, t.f.t_i32), "g", LF_ARG);
    m = HB_local(&t.f, b, HB_mut(&t.f, t.f.t_i32), "m", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_MUT, LV_USER, false, HB_place(&t.f, b, g));
    s = HB_st_unsafe(&t.f, true, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, m),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_MUT,
                               HB_place(&t.f, b, g), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    s = HB_st_unsafe(&t.f, false, 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    /* Write to a `const` top-level global outside `unsafe`: E003. */
    fxa_init(&t);
    b = HB_body(&t.f, "static_data");
    {
        SirGlobal *gs = arena_alloc(t.f.a, sizeof *gs);

        memset(gs, 0, sizeof *gs);
        gs[0].name = HB_sym(&t.f, "G");
        gs[0].ty = t.f.t_i32;
        gs[0].is_var = 0;
        b->globals = gs;
        b->nglobals = 1;
    }
    b0 = HB_block(b);
    b->entry = b0;
    s = HB_st_assign(&t.f, HB_place_global(&t.f, b, 0),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E003") != NULL);
    free(txt);
    fxa_free(&t);

    /* `self: mut` call through a shared receiver: E003. */
    fxa_init(&t);
    b = HB_body(&t.f, "self_mut_ref");
    r = HB_local(&t.f, b, HB_ref(&t.f, t.f.t_i32), "r", LF_ARG);
    b0 = HB_block(b);
    {
        SirBlock b1 = HB_block(b);
        SirSig *sig = HB_sig(&t.f, t.f.t_void);
        SirOperand arg;
        SirTerm tm;

        sig->recv = 3;
        b->entry = b0;
        dr = HB_deref(&t.f, b, HB_place(&t.f, b, r), t.f.t_i32);
        arg = HB_op_place(dr, t.f.t_i32, SO_COPY);
        tm = HB_call(&t.f, HB_callee_fn(1, sig), &arg, 1, HB_no_place(),
                     b1, NULL, 0);
        term_pos(&t, &tm);
        HB_term(b, b0, tm);
        HB_term(b, b1, HB_return(&t.f));
    }
    rc = conflict_run(&t.cx, b, NULL, NULL);
    CHECK_EQ_INT(rc, 1);
    txt = diag_text(&t);
    CHECK(txt && strstr(txt, "E003") != NULL);
    free(txt);
    fxa_free(&t);
}

/* ---- Q124 guard loan liveness ---- */

static int run_guard_flow(AFx *t, SirBody *b, SirLoan l) {
    LoanFlow lf;
    RegionCx rcx;
    Bits *ins, *act;
    uint32_t i;

    ins = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *ins);
    act = arena_alloc(t->f.a, (size_t)b->nblocks * sizeof *act);
    for (i = 0; i < b->nblocks; i++) {
        ins[i] = *bits_new(t->f.a, b->nloans);
        act[i] = *bits_new(t->f.a, b->nloans);
        bits_set(&ins[i], l);           /* over-approximate like loanscope */
    }
    memset(&lf, 0, sizeof lf);
    lf.in_scope_entry = ins;
    lf.active_entry = act;
    memset(&rcx, 0, sizeof rcx);
    return conflict_run(&t->cx, b, &rcx, &lf);
}

static void test_guard_loan_liveness(void) {
    AFx t;
    SirBody *b;
    SirLocal x, y, bnd, tt;
    SirBlock b0, b1, b2, b3;
    SirStmt s;
    SirTerm tm;
    SirLoan l;
    SirCase cs[1];
    int rc;

    /* The guard binding local `bnd` is used only during the guard; the arm
     * body overwrites it before the scrutinee is moved. */
    fxa_init(&t);
    b = HB_body(&t.f, "guard_ok");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    bnd = HB_local(&t.f, b, t.f.t_i32, "bnd", LF_VAR);
    tt = HB_local(&t.f, b, t.f.t_i32, "t", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_SHARED, LV_GUARD, false, HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, bnd),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_goto(&t.f, b1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tt),
                     HB_rv_use(&t.f, t.f.t_i32, HB_op_copy(&t.f, b, bnd)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    cs[0].value = 1;
    cs[0].target = b2;
    tm = HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3,
                   SW_IF, SIR_NONE, SIR_NONE, SIR_NONE);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, bnd),
                     HB_rv_use(&t.f, t.f.t_i32, HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b2, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32, HB_op_move(&t.f, b, x)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b2, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b2, tm);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b3, tm);
    HB_finish(b);
    rc = run_guard_flow(&t, b, l);
    CHECK_EQ_INT(rc, 0);
    fxa_free(&t);

    /* While the guard binding is still live, moving the scrutinee conflicts
     * with the shared guard loan. */
    fxa_init(&t);
    b = HB_body(&t.f, "guard_conflict");
    x = HB_local(&t.f, b, t.f.t_i32, "x", LF_VAR);
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    bnd = HB_local(&t.f, b, t.f.t_i32, "bnd", LF_VAR);
    tt = HB_local(&t.f, b, t.f.t_i32, "t", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    l = HB_loan(&t.f, b, SB_SHARED, LV_GUARD, false, HB_place(&t.f, b, x));
    s = HB_st_assign(&t.f, HB_place(&t.f, b, bnd),
                     HB_rv_ref(&t.f, t.f.t_i32, SB_SHARED,
                               HB_place(&t.f, b, x), l), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    tm = HB_goto(&t.f, b1);
    term_pos(&t, &tm);
    HB_term(b, b0, tm);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32, HB_op_move(&t.f, b, x)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    s = HB_st_assign(&t.f, HB_place(&t.f, b, tt),
                     HB_rv_use(&t.f, t.f.t_i32, HB_op_copy(&t.f, b, bnd)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b1, s);
    tm = HB_return(&t.f);
    term_pos(&t, &tm);
    HB_term(b, b1, tm);
    HB_finish(b);
    rc = run_guard_flow(&t, b, l);
    CHECK_EQ_INT(rc, 1);
    fxa_free(&t);
}

/* ---- Q155 derived borrow (Deref guard) and null contexts ---- */

static void test_guard_and_empty(void) {
    AFx t;
    SirBody *b;
    SirLocal g, y;
    SirBlock b0;
    SirStmt s;
    SirLoan l;
    LoanFlow lf;
    RegionCx rcx;
    uint32_t i;

    /* A derived (deref-call) loan on g: moving, dropping or reassigning g
     * while it lives is E001. */
    for (i = 0; i < 3; i++) {
        fxa_init(&t);
        b = HB_body(&t.f, "deref_guard");
        g = HB_local(&t.f, b, t.f.t_i32, "g", LF_VAR);
        y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        l = HB_loan(&t.f, b, SB_MUT, LV_DEREF_CALL, false,
                    HB_place(&t.f, b, g));
        if (i == 0)
            s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                             HB_rv_use(&t.f, t.f.t_i32,
                                       HB_op_move(&t.f, b, g)), 0);
        else if (i == 1)
            s = HB_st_drop(&t.f, HB_place(&t.f, b, g), DROP_SCOPE, 0);
        else
            s = HB_st_assign(&t.f, HB_place(&t.f, b, g),
                             HB_rv_use(&t.f, t.f.t_i32,
                                       HB_op_const(t.f.t_i32)), 0);
        st_pos(&t, &s);
        HB_stmt(b, b0, s);
        HB_term(b, b0, HB_return(&t.f));
        CHECK_EQ_INT(run_flow(&t, b, &l, 1, &l, 1), 1);
        fxa_free(&t);
    }

    /* Null and empty region/loan contexts are handled gracefully. */
    fxa_init(&t);
    b = HB_body(&t.f, "empty_ctx");
    y = HB_local(&t.f, b, t.f.t_i32, "y", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    s = HB_st_assign(&t.f, HB_place(&t.f, b, y),
                     HB_rv_use(&t.f, t.f.t_i32,
                               HB_op_const(t.f.t_i32)), 0);
    st_pos(&t, &s);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&t.f));
    CHECK_EQ_INT(conflict_run(&t.cx, b, NULL, NULL), 0);
    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    CHECK_EQ_INT(conflict_run(&t.cx, b, &rcx, &lf), 0);
    CHECK_EQ_INT(conflict_run(NULL, b, &rcx, &lf), 0);
    CHECK_EQ_INT(conflict_run(&t.cx, NULL, &rcx, &lf), 0);
    fxa_free(&t);
}

int main(void) {
    test_access_list();
    test_matrix();
    test_disjoint_fields();
    test_two_phase_activation();
    test_static_rules();
    test_guard_loan_liveness();
    test_guard_and_empty();
    TEST_MAIN_END();
}
