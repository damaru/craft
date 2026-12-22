/* Unit checks for the M5d scaffolding and unsafe boundary: the Send/Sync,
 * unsafe-operation and growth tables; intrinsic flag rules (scope regions,
 * task starts, barriers, may-block calls); and unsafe_run's E400, E401 and
 * E407 checks (including the target_features rule and setjmp positions). */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "check/intrin_rules.h"
#include "check/unsafe_setjmp.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "syntax/ast.h"

/* ---- table checks ---- */

static void test_sendsync_table(void) {
    static const struct { const char *line; const char *sr; const char *yr; } rows[] = {
#define SYNCSEND(id, line, sr, yr, fl) { line, #sr, #yr },
#include "check/tab/sendsync.def"
#undef SYNCSEND
    };
    uint32_t i, n = (uint32_t)(sizeof rows / sizeof rows[0]);

    CHECK_EQ_INT(n, 13);
    for (i = 0; i < n; i++) {
        CHECK(rows[i].line != NULL && rows[i].line[0] != 0);
        CHECK(strncmp(rows[i].sr, "SS_R_", 5) == 0);
        CHECK(strncmp(rows[i].yr, "SS_R_", 5) == 0);
    }
    CHECK(strstr(rows[0].line, "integers") != NULL);
    CHECK(strstr(rows[1].line, "dyn_ref") != NULL);
    CHECK(strstr(rows[3].line, "dyn_own") != NULL);
    CHECK(strstr(rows[6].line, "ptr(T)") != NULL);
    CHECK(strstr(rows[7].line, "gc(T)") != NULL);
    CHECK(strstr(rows[8].line, "Task(s, T)") != NULL);
    CHECK(strstr(rows[9].line, "Rc(T)") != NULL);
    CHECK(strstr(rows[11].line, "MutexGuard") != NULL);
    CHECK(strstr(rows[12].line, "JmpBuf") != NULL);
    CHECK_EQ_STR(rows[6].sr, "SS_R_NO");
    CHECK_EQ_STR(rows[6].yr, "SS_R_NO");
    CHECK_EQ_STR(rows[8].sr, "SS_R_NO");
    CHECK_EQ_STR(rows[8].yr, "SS_R_ARG_SYNC");
}

static void test_unsafe_ops_table(void) {
    static const struct { const char *code; const char *title; } rows[] = {
#define UNSAFE_OP(id, code, title, detail) { #code, title },
#include "check/tab/unsafe_ops.def"
#undef UNSAFE_OP
    };
    uint32_t i, n = (uint32_t)(sizeof rows / sizeof rows[0]), n400 = 0, n401 = 0;
    bool has_asm = false, has_vec = false, has_target = false, has_global = false;

    CHECK_EQ_INT(n, 13);
    for (i = 0; i < n; i++) {
        if (strcmp(rows[i].code, "E_400") == 0)
            n400++;
        if (strcmp(rows[i].code, "E_401") == 0)
            n401++;
        if (strstr(rows[i].title, "assembly") != NULL)
            has_asm = true;
        if (strstr(rows[i].title, "vector") != NULL)
            has_vec = true;
        if (strstr(rows[i].title, "target-feature") != NULL)
            has_target = true;
        if (strstr(rows[i].title, "variable global") != NULL)
            has_global = true;
    }
    CHECK_EQ_INT(n400, 12);
    CHECK_EQ_INT(n401, 1);
    CHECK(has_asm);
    CHECK(has_vec);
    CHECK(has_target);
    CHECK(has_global);
}

static void test_growth_table(void) {
    static const char *const rows[] = {
#define GROWTH(name) name,
#include "check/tab/growth.def"
#undef GROWTH
    };
    uint32_t i, n = (uint32_t)(sizeof rows / sizeof rows[0]);
    bool has_push = false, has_vec_reserve = false, has_map_set = false;
    bool has_hmap = false, has_set = false, has_writer = false;

    CHECK_EQ_INT(n, 23);
    for (i = 0; i < n; i++) {
        CHECK(rows[i] != NULL && strchr(rows[i], '.') != NULL);
        if (strcmp(rows[i], "std/vec.Vec.push") == 0)
            has_push = true;
        if (strcmp(rows[i], "std/vec.Vec.try_reserve") == 0)
            has_vec_reserve = true;
        if (strcmp(rows[i], "std/map.Map.set") == 0)
            has_map_set = true;
        if (strcmp(rows[i], "std/map.HashMap.shrink_to_fit") == 0)
            has_hmap = true;
        if (strcmp(rows[i], "std/map.Set.insert") == 0)
            has_set = true;
        if (strcmp(rows[i], "std/vec.Vec.write_bytes") == 0)
            has_writer = true;
    }
    CHECK(has_push);
    CHECK(has_vec_reserve);
    CHECK(has_map_set);
    CHECK(has_hmap);
    CHECK(has_set);
    CHECK(has_writer);
}

/* ---- intrinsic rules ---- */

static void test_intrin_rules(void) {
    Hb f;
    SirBody *b;
    SirLocal tok, child, cap1, cap2, task, h1, h2;
    SirBlock b0, b1, b2, b3, b4, b5, b6, b7, b8, b9;
    SirOperand a4[4], a3[3], a1[1];
    SirTerm t;
    IrTaskStart ts;
    RegionCx rcx;

    HB_init(&f);
    b = HB_body(&f, "scope_body");
    tok = HB_local(&f, b, f.t_i32, "tok", LF_TEMP);
    child = HB_local(&f, b, f.t_i32, "child", LF_VAR);
    cap1 = HB_local(&f, b, HB_ref(&f, f.t_i32), "c1", LF_VAR);
    cap2 = HB_local(&f, b, HB_mut(&f, f.t_i32), "c2", LF_VAR);
    task = HB_local(&f, b, f.t_i32, "task", LF_VAR);
    h1 = HB_local(&f, b, f.t_i32, "h1", LF_VAR);
    h2 = HB_local(&f, b, f.t_i32, "h2", LF_VAR);
    b0 = HB_block(b); b1 = HB_block(b); b2 = HB_block(b); b3 = HB_block(b);
    b4 = HB_block(b); b5 = HB_block(b); b6 = HB_block(b); b7 = HB_block(b);
    b8 = HB_block(b); b9 = HB_block(b);
    b->entry = b0;

    HB_term(b, b0, HB_intrin_call0(&f, IN_SCOPE_ENTER, HB_place(&f, b, tok), b1));
    a4[0] = HB_op_copy(&f, b, tok);
    a4[1] = HB_op_copy(&f, b, child);
    a4[2] = HB_op_copy(&f, b, cap1);
    a4[3] = HB_op_copy(&f, b, cap2);
    HB_term(b, b1, HB_intrin_call(&f, IN_TASK_START, a4, 4,
                                  HB_place(&f, b, task), b2, NULL, 0));
    a3[0] = HB_op_copy(&f, b, tok);
    a3[1] = HB_op_copy(&f, b, h1);
    a3[2] = HB_op_copy(&f, b, h2);
    HB_term(b, b2, HB_intrin_call(&f, IN_SCOPE_BARRIER, a3, 3,
                                  HB_no_place(), b3, NULL, 0));
    HB_term(b, b3, HB_intrin_call0(&f, IN_TASK_JOIN, HB_no_place(), b4));
    HB_term(b, b4, HB_intrin_call0(&f, IN_SLEEP, HB_no_place(), b5));
    HB_term(b, b5, HB_intrin_call0(&f, IN_CHECKPOINT, HB_no_place(), b6));
    HB_term(b, b6, HB_intrin_call0(&f, IN_TASK_CANCEL, HB_no_place(), b7));
    a1[0] = HB_op_copy(&f, b, tok);
    HB_term(b, b7, HB_intrin_call(&f, IN_SCOPE_TAKE_ERR, a1, 1,
                                  HB_no_place(), b8, NULL, 0));
    HB_term(b, b8, HB_intrin_call(&f, IN_SELECT, a1, 1, HB_no_place(), b9,
                                  NULL, 0));
    HB_term(b, b9, HB_return(&f));
    HB_finish(b);

    CHECK(ir_is_scope_enter(&b->blocks[b0].term));
    CHECK(!ir_is_scope_enter(&b->blocks[b1].term));
    CHECK(ir_is_task_start(&b->blocks[b1].term));
    CHECK(ir_is_barrier(&b->blocks[b2].term));
    CHECK(ir_is_scope_arg(&b->blocks[b2].term));
    CHECK(ir_is_may_block(&b->blocks[b2].term));
    CHECK(ir_is_may_block(&b->blocks[b3].term));
    CHECK(ir_is_may_block(&b->blocks[b4].term));
    CHECK(ir_is_may_block(&b->blocks[b5].term));
    CHECK(!ir_is_may_block(&b->blocks[b6].term));
    CHECK(!ir_is_may_block(&b->blocks[b7].term));
    CHECK(ir_is_may_block(&b->blocks[b8].term));
    CHECK_EQ_INT(ir_call_flags(&b->blocks[b1].term),
                 (uint32_t)(IF_SCOPE_ARG | IF_CAPTURES));
    CHECK(ir_term_may_block(&b->blocks[b4].term));
    CHECK_EQ_INT(ir_may_block_count(b), 5);
    CHECK(ir_block_has_may_block(b, b8));
    CHECK(!ir_block_has_may_block(b, b6));

    CHECK_EQ_INT(ir_scope_enter_count(b), 1);
    CHECK(ir_scope_enter_at(b, b0));
    CHECK_EQ_INT(ir_scope_enter_block(b, 0), b0);
    CHECK_EQ_INT(ir_scope_enter_block(b, 1), SIR_NONE);
    CHECK_EQ_INT(ir_scope_enter_rank(b, b0), 0);
    CHECK_EQ_INT(ir_scope_enter_rank(b, b1), SIR_NONE);
    CHECK_EQ_INT(ir_scope_enter_block_for_token(b, &a1[0]), b0);
    CHECK_EQ_INT(ir_scope_enter_block_for_token(b, NULL), SIR_NONE);

    memset(&rcx, 0, sizeof rcx);
    rcx.body = b;
    rcx.nuniv = 0;
    rcx.nvars = 8;
    CHECK_EQ_INT(ir_scope_var_for_block(&rcx, b0), 1);
    CHECK_EQ_INT(ir_scope_var_for_block(&rcx, b1), SIR_NONE);
    CHECK_EQ_INT(ir_scope_var_for_token(&rcx, b, &a1[0]), 1);

    CHECK_EQ_INT(ir_task_start_count(b), 1);
    CHECK(ir_task_start_at(b, b1, &ts));
    CHECK_EQ_INT(ts.block, b1);
    CHECK(ts.term == &b->blocks[b1].term);
    CHECK_EQ_INT(ts.narg, 4);
    CHECK_EQ_INT(ts.dest_local, task);
    CHECK_EQ_INT(ir_arg_local(ts.token), tok);
    CHECK_EQ_INT(ir_arg_local(ts.child), child);
    CHECK_EQ_INT(ts.ncapture, 2);
    CHECK_EQ_INT(ir_task_capture_count(&b->blocks[b1].term), 2);
    CHECK_EQ_INT(ir_arg_local(ir_task_capture(&b->blocks[b1].term, 0)), cap1);
    CHECK_EQ_INT(ir_arg_local(ir_task_capture(&b->blocks[b1].term, 1)), cap2);
    CHECK(ir_task_capture(&b->blocks[b1].term, 2) == NULL);
    CHECK_EQ_INT(ir_arg_local(ir_task_token(&b->blocks[b1].term)), tok);
    CHECK_EQ_INT(ir_arg_local(ir_task_child(&b->blocks[b1].term)), child);
    CHECK_EQ_INT(ir_capture_class(b, ir_task_capture(&b->blocks[b1].term, 0)),
                 IR_CAP_BORROW_SHARED);
    CHECK_EQ_INT(ir_capture_class(b, ir_task_capture(&b->blocks[b1].term, 1)),
                 IR_CAP_BORROW_MUT);
    CHECK(ir_capture_is_borrow(b, ir_task_capture(&b->blocks[b1].term, 0)));
    CHECK(ir_capture_is_borrow(b, ir_task_capture(&b->blocks[b1].term, 1)));
    CHECK_EQ_INT(ir_capture_class(b, ir_task_child(&b->blocks[b1].term)),
                 IR_CAP_VALUE);
    CHECK(!ir_capture_is_borrow(b, ir_task_child(&b->blocks[b1].term)));
    CHECK(!ir_task_start_at(b, b0, &ts));

    CHECK_EQ_INT(ir_barrier_handle_count(&b->blocks[b2].term), 2);
    CHECK_EQ_INT(ir_arg_local(ir_barrier_handle(&b->blocks[b2].term, 0)), h1);
    CHECK_EQ_INT(ir_arg_local(ir_barrier_handle(&b->blocks[b2].term, 1)), h2);
    CHECK(ir_barrier_handle(&b->blocks[b2].term, 2) == NULL);

    t = b->blocks[b1].term;
    CHECK(ir_call_intrin(&t, NULL, NULL));
    t.kind = (uint8_t)TM_RETURN;
    CHECK(!ir_call_intrin(&t, NULL, NULL));
    HB_free(&f);
}

/* ---- unsafe_run diagnostics ---- */

typedef struct Fix {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
} Fix;

static void fix_open(Fix *x) {
    static const char text[] =
        "l1\nl2\nl3\nl4\nl5\nl6\nl7\nl8\nl9\nl10\n";

    HB_init(&x->f);
    x->sm = srcmap_new();
    x->f.at.file = srcmap_add(x->sm, "t.craft", text, strlen(text));
    x->f.at.off = 0;
    x->d = diags_new(x->sm);
    HB_cx(&x->f, &x->cx, x->d);
}

static void fix_close(Fix *x) {
    diags_free(x->d);
    srcmap_free(x->sm);
    HB_free(&x->f);
}

static unsigned count_sub(const char *s, const char *sub) {
    unsigned n = 0;

    if (!s || !sub || !sub[0])
        return 0;
    while ((s = strstr(s, sub)) != NULL) {
        n++;
        s += strlen(sub);
    }
    return n;
}

static void count_codes(Fix *x, unsigned *e400, unsigned *e401, unsigned *e407) {
    char *buf = NULL;
    size_t len = 0;
    FILE *ms = open_memstream(&buf, &len);

    diags_print(x->d, ms, true);
    fclose(ms);
    if (e400)
        *e400 = count_sub(buf, "\"code\":\"E400\"");
    if (e401)
        *e401 = count_sub(buf, "\"code\":\"E401\"");
    if (e407)
        *e407 = count_sub(buf, "\"code\":\"E407\"");
    free(buf);
}

static void expect_codes(Fix *x, int rc, unsigned e400, unsigned e401,
                         unsigned e407) {
    unsigned a = 0, b = 0, c = 0;
    unsigned total = e400 + e401 + e407;

    CHECK_EQ_INT(rc, (int)total);
    CHECK_EQ_INT(diags_count(x->d, SEV_ERROR), total);
    count_codes(x, &a, &b, &c);
    CHECK_EQ_INT(a, e400);
    CHECK_EQ_INT(b, e401);
    CHECK_EQ_INT(c, e407);
}

static void test_unsafe_ops(void) {
    Fix x;
    SirBody *b;
    SirTy pty, uty;
    SirLocal p, q, u, v;
    SirBlock b0;
    SirPlace pd, uf;
    SirStmt s;
    SirTerm t;

    /* Raw-pointer dereference: E400 outside unsafe, clean inside. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    b = HB_body(&x.f, "raw_deref");
    p = HB_local(&x.f, b, pty, "p", LF_VAR);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    pd = HB_deref(&x.f, b, HB_place(&x.f, b, p), pty);
    s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                     HB_rv_use(&x.f, x.f.t_i32,
                               HB_op_place(pd, x.f.t_i32, SO_COPY)), 0);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    s.flags = SF_UNSAFE;
    b->blocks[b0].stmt[0] = s;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Raw-pointer arithmetic and ordered comparison. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    b = HB_body(&x.f, "ptr_arith");
    p = HB_local(&x.f, b, pty, "p", LF_VAR);
    q = HB_local(&x.f, b, pty, "q", LF_VAR);
    v = HB_local(&x.f, b, x.f.t_bool, "c", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    s = HB_st_assign(&x.f, HB_place(&x.f, b, q),
                     HB_rv_binary(&x.f, pty, (uint8_t)BIN_ADD,
                                  HB_op_copy(&x.f, b, p),
                                  HB_op_const(x.f.t_i32)), 0);
    HB_stmt(b, b0, s);
    s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                     HB_rv_binary(&x.f, x.f.t_bool, (uint8_t)BIN_LT,
                                  HB_op_copy(&x.f, b, p),
                                  HB_op_copy(&x.f, b, q)), 0);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 2);
    expect_codes(&x, 2, 2, 0, 0);
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    b->blocks[b0].stmt[0].flags = SF_UNSAFE;
    b->blocks[b0].stmt[1].flags = SF_UNSAFE;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Raw-pointer to borrow cast. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    b = HB_body(&x.f, "ptr_cast");
    p = HB_local(&x.f, b, pty, "p", LF_VAR);
    v = HB_local(&x.f, b, HB_ref(&x.f, x.f.t_i32), "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                     HB_rv_cast(&x.f, b->locals[v].ty, SCK_RAW_TO_BORROW,
                                HB_op_copy(&x.f, b, p)), 0);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    b->blocks[b0].stmt[0].flags = SF_UNSAFE;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Reinterpreting pointer cast: own/ptr and ptr/integer casts are E400
     * outside unsafe and clean inside. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    {
        SirTy oty = HB_own(&x.f, x.f.t_i32);
        SirLocal o;

        b = HB_body(&x.f, "ptr_cast_reinterpret");
        o = HB_local(&x.f, b, oty, "o", LF_VAR);
        p = HB_local(&x.f, b, pty, "p", LF_VAR);
        v = HB_local(&x.f, b, x.f.t_i64, "n", LF_VAR);
        b0 = HB_block(b);
        b->entry = b0;
        /* P0: reinterpret an own pointer as a raw pointer. */
        s = HB_st_assign(&x.f, HB_place(&x.f, b, p),
                         HB_rv_cast(&x.f, pty, SCK_BORROW_TO_RAW,
                                    HB_op_copy(&x.f, b, o)), 0);
        s.org.pos.off = 1;
        HB_stmt(b, b0, s);
        /* P1: reinterpret raw pointer as integer. */
        s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                         HB_rv_cast(&x.f, x.f.t_i64, SCK_OTHER,
                                    HB_op_copy(&x.f, b, p)), 0);
        s.org.pos.off = 2;
        HB_stmt(b, b0, s);
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 2);
        expect_codes(&x, 2, 2, 0, 0);
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        b->blocks[b0].stmt[0].flags = SF_UNSAFE;
        b->blocks[b0].stmt[1].flags = SF_UNSAFE;
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
    }
    fix_close(&x);

    /* Union field read is E400; a union field write is safe. */
    fix_open(&x);
    uty = HB_ty_named(&x.f, STK_UNION, "U");
    b = HB_body(&x.f, "union_read");
    u = HB_local(&x.f, b, uty, "u", LF_VAR);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    uf = HB_field(&x.f, b, HB_place(&x.f, b, u), 0, uty);
    s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                     HB_rv_use(&x.f, x.f.t_i32,
                               HB_op_place(uf, x.f.t_i32, SO_COPY)), 0);
    HB_stmt(b, b0, s);
    HB_term(b, b0, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    s = HB_st_assign(&x.f, uf,
                     HB_rv_use(&x.f, x.f.t_i32,
                               HB_op_const(x.f.t_i32)), 0);
    b->blocks[b0].stmt[0] = s;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    /* A union field read inside unsafe is accepted. */
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                     HB_rv_use(&x.f, x.f.t_i32,
                               HB_op_place(uf, x.f.t_i32, SO_COPY)), 0);
    s.flags = SF_UNSAFE;
    b->blocks[b0].stmt[0] = s;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Unsafe/foreign call and IF_UNSAFE intrinsics. */
    fix_open(&x);
    b = HB_body(&x.f, "calls");
    b0 = HB_block(b);
    b->entry = b0;
    {
        SirBlock b1 = HB_block(b);
        SirSig *sig = HB_sig(&x.f, x.f.t_void);
        SirCallee cal = HB_callee_fn(1, sig);

        cal.is_unsafe = 1;
        HB_term(b, b0, HB_call(&x.f, cal, NULL, 0, HB_no_place(), b1, NULL, 0));
        HB_term(b, b1, HB_return(&x.f));
    }
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    b->blocks[0].term.flags = SF_UNSAFE;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    fix_open(&x);
    b = HB_body(&x.f, "intrinsics");
    {
        SirBlock b0 = HB_block(b), b1 = HB_block(b), b2 = HB_block(b);
        SirBlock b3 = HB_block(b), b4 = HB_block(b), b5 = HB_block(b);
        SirBlock b6 = HB_block(b), b7 = HB_block(b);

        b->entry = b0;
        HB_term(b, b0, HB_intrin_call0(&x.f, IN_VOLATILE_READ, HB_no_place(), b1));
        HB_term(b, b1, HB_intrin_call0(&x.f, IN_VOLATILE_WRITE, HB_no_place(), b2));
        HB_term(b, b2, HB_intrin_call0(&x.f, IN_GET_UNCHECKED, HB_no_place(), b3));
        HB_term(b, b3, HB_intrin_call0(&x.f, IN_GET_UNCHECKED_MUT, HB_no_place(), b4));
        HB_term(b, b4, HB_intrin_call0(&x.f, IN_ASM, HB_no_place(), b5));
        HB_term(b, b5, HB_intrin_call0(&x.f, IN_VEC_LOAD_UNCHECKED, HB_no_place(), b6));
        HB_term(b, b6, HB_intrin_call0(&x.f, IN_VEC_STORE_UNCHECKED, HB_no_place(), b7));
        HB_term(b, b7, HB_return(&x.f));
        for (uint32_t k = 0; k < 7; k++) {
            b->blocks[k].term.org.pos.off = k + 1;
        }
        /* Every intrinsic is E400 outside unsafe ... */
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 7);
        expect_codes(&x, 7, 7, 0, 0);
        /* ... and accepted inside it. */
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        for (uint32_t k = 0; k + 1 < b->nblocks; k++)
            b->blocks[k].term.flags = SF_UNSAFE;
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
    }
    fix_close(&x);

    /* A var global read/write/borrow is E401; a const global is fine. */
    fix_open(&x);
    b = HB_body(&x.f, "global");
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    {
        SirGlobal *gs = arena_alloc(x.f.a, sizeof *gs);

        memset(gs, 0, sizeof *gs);
        gs[0].is_var = 1;
        gs[0].ty = x.f.t_i32;
        gs[0].name = HB_sym(&x.f, "G");
        b->globals = gs;
        b->nglobals = 1;
    }
    {
        SirLocal rr = HB_local(&x.f, b, HB_ref(&x.f, x.f.t_i32), "rr", LF_VAR);

        b0 = HB_block(b);
        b->entry = b0;
        /* P0: read G. */
        s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                         HB_rv_use(&x.f, x.f.t_i32,
                                   HB_op_place(HB_place_global(&x.f, b, 0),
                                               x.f.t_i32, SO_COPY)), 0);
        HB_stmt(b, b0, s);
        /* P1: write G. */
        s = HB_st_assign(&x.f, HB_place_global(&x.f, b, 0),
                         HB_rv_use(&x.f, x.f.t_i32, HB_op_const(x.f.t_i32)), 0);
        HB_stmt(b, b0, s);
        /* P2: borrow &G. */
        s = HB_st_assign(&x.f, HB_place(&x.f, b, rr),
                         HB_rv_ref(&x.f, x.f.t_i32, SB_SHARED,
                                   HB_place_global(&x.f, b, 0), SIR_NONE), 0);
        HB_stmt(b, b0, s);
        HB_term(b, b0, HB_return(&x.f));
        for (uint32_t k = 0; k < 3; k++) {
            b->blocks[b0].stmt[k].org.pos.off = k + 1;
        }
        HB_finish(b);
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 3);
        expect_codes(&x, 3, 0, 3, 0);
        /* Inside unsafe all three are accepted. */
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        for (uint32_t k = 0; k < 3; k++)
            b->blocks[b0].stmt[k].flags = SF_UNSAFE;
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
        /* A const global is accepted outside unsafe as well. */
        b->globals[0].is_var = 0;
        for (uint32_t k = 0; k < 3; k++)
            b->blocks[b0].stmt[k].flags = 0;
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
    }
    fix_close(&x);

    /* Unsafe markers (`in_unsafe` on SIR statements/blocks): a marker region
     * covers the enclosed dereference and carries across a terminator until
     * the matching END. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    b = HB_body(&x.f, "unsafe_markers");
    p = HB_local(&x.f, b, pty, "p", LF_VAR);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    {
        SirBlock b0 = HB_block(b), b1 = HB_block(b), b2 = HB_block(b);

        b->entry = b0;
        HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, v),
                                    HB_rv_use(&x.f, x.f.t_i32,
                                              HB_op_place(HB_deref(&x.f, b, HB_place(&x.f, b, p), pty),
                                                          x.f.t_i32, SO_COPY)), 0));
        HB_stmt(b, b0, HB_st_unsafe(&x.f, false, 0));
        HB_term(b, b0, HB_goto(&x.f, b1));
        /* b1: entering with no marker (outside). */
        HB_stmt(b, b1, HB_st_assign(&x.f, HB_place(&x.f, b, v),
                                    HB_rv_use(&x.f, x.f.t_i32,
                                              HB_op_place(HB_deref(&x.f, b, HB_place(&x.f, b, p), pty),
                                                          x.f.t_i32, SO_COPY)), 0));
        HB_term(b, b1, HB_goto(&x.f, b2));
        HB_term(b, b2, HB_return(&x.f));
        HB_finish(b);
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
        expect_codes(&x, 1, 1, 0, 0);
        /* A BEGIN carried across a terminator stays inside until END. */
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        b->blocks[b1].stmt[0].flags = 0;
        b->blocks[b0].stmt[2].kind = ST_DEFER_ARM;  /* remove END */
        HB_stmt(b, b2, HB_st_unsafe(&x.f, false, 0));
        HB_finish(b);
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
    }
    fix_close(&x);

    /* The body of an `unsafe fn` is not an unsafe region: raw dereference is
     * E400 in it unless its own `unsafe` block marks the operation. */
    fix_open(&x);
    pty = HB_ptr(&x.f, x.f.t_i32);
    b = HB_body(&x.f, "unsafe_fn_body");
    b->decl = 77;
    p = HB_local(&x.f, b, pty, "p", LF_VAR);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    {
        HirUnit unit;
        HirUnit *units[1];
        HirDef fn;
        HirDef *items[1];
        Node fnnode;
        Sema sema;
        SirBlock b0 = HB_block(b);

        memset(&unit, 0, sizeof unit);
        memset(&fn, 0, sizeof fn);
        memset(&fnnode, 0, sizeof fnnode);
        fn.kind = DK_FN;
        fn.flags = DF_UNSAFE;
        fn.ast = &fnnode;
        fnnode.id = 77;
        items[0] = &fn;
        unit.items.v = items;
        unit.items.n = 1;
        units[0] = &unit;
        memset(&sema, 0, sizeof sema);
        sema.units = units;
        sema.nunits = 1;
        x.cx.sema = &sema;
        b->entry = b0;
        s = HB_st_assign(&x.f, HB_place(&x.f, b, v),
                         HB_rv_use(&x.f, x.f.t_i32,
                                   HB_op_place(HB_deref(&x.f, b, HB_place(&x.f, b, p), pty),
                                               x.f.t_i32, SO_COPY)), 0);
        HB_stmt(b, b0, s);
        HB_term(b, b0, HB_return(&x.f));
        HB_finish(b);
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
        expect_codes(&x, 1, 1, 0, 0);
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        b->blocks[b0].stmt[0].flags = SF_UNSAFE;
        CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
        expect_codes(&x, 0, 0, 0, 0);
    }
    fix_close(&x);

    (void)t;
}

static void test_target_features(void) {
    Fix x;
    SirBody *b;
    SirBlock b0, b1;
    HirDef callee, caller;
    HirUnit unit;
    HirUnit *units[1];
    HirDef *items[1];
    Node cn, callern;
    Sym fsym[2];
    Sema sema;
    TargetCfg cfg;
    char *feats[2];
    SirSig *sig;
    SirCallee cal;
    SirTerm term;

    tcfg_host(&cfg);
    fix_open(&x);
    memset(&unit, 0, sizeof unit);
    memset(&callee, 0, sizeof callee);
    memset(&caller, 0, sizeof caller);
    memset(&cn, 0, sizeof cn);
    memset(&callern, 0, sizeof callern);
    fsym[0] = HB_sym(&x.f, "avx2");
    fsym[1] = HB_sym(&x.f, "fma");
    callee.kind = DK_FN;
    callee.attrs.features = fsym;
    callee.attrs.nfeatures = 1;
    callern.id = 42;
    caller.kind = DK_FN;
    caller.ast = &callern;
    items[0] = &caller;
    unit.items.v = items;
    unit.items.n = 1;
    units[0] = &unit;
    memset(&sema, 0, sizeof sema);
    sema.in = x.f.names;
    sema.opts.tcfg = &cfg;
    sema.units = units;
    sema.nunits = 1;
    x.cx.sema = &sema;

    b = HB_body(&x.f, "feat");
    b->decl = 42;
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    sig = HB_sig(&x.f, x.f.t_void);
    cal = HB_callee_fn(7, sig);
    cal.def = &callee;
    term = HB_call(&x.f, cal, NULL, 0, HB_no_place(), b1, NULL, 0);
    HB_term(b, b0, term);
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);

    /* Missing target feature and no caller superset: E400. */
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);

    /* The target guarantees the feature. */
    feats[0] = "avx2";
    feats[1] = "fma";
    cfg.features = feats;
    cfg.nfeatures = 1;
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);

    /* Target lacks it, but the caller declares a superset. */
    cfg.nfeatures = 0;
    callern.id = 42;
    caller.ast = &callern;
    caller.attrs.features = fsym;
    caller.attrs.nfeatures = 2;
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);

    /* Inside unsafe the call is allowed even without the features. */
    caller.attrs.nfeatures = 0;
    b->blocks[b0].term.flags = SF_UNSAFE;
    diags_free(x.d);
    x.d = diags_new(x.sm);
    x.cx.diags = x.d;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);
}

/* ---- setjmp (E407) ---- */

static SirTerm sj_call(Hb *f, SirBody *b, SirLocal dst, SirBlock target,
                       const HirExpr *hexpr) {
    SirTerm t = HB_intrin_call(f, IN_SETJMP, NULL, 0,
                               HB_place(f, b, dst), target, NULL, 0);

    t.flags = SF_UNSAFE;
    t.org.hexpr = hexpr;
    return t;
}

static SirTerm sj_switch(Hb *f, SirBody *b, SirLocal discr, SirBlock target,
                         SirBlock other, SwitchOrigin ok, const HirExpr *hexpr) {
    SirCase cs[1];
    SirTerm t;

    cs[0].value = 1;
    cs[0].target = target;
    t = HB_switch(f, HB_op_copy(f, b, discr), cs, 1, other, ok, 7, 7,
                  SIR_NONE);
    t.org.hexpr = hexpr;
    return t;
}

static void test_setjmp_positions(void) {
    Fix x;
    SirBody *b;
    SirLocal t, v, cmp;
    SirBlock b0, b1, b2, b3;
    HirExpr eq, un, callh;
    SirStmt s;
    SirTerm term;

    memset(&eq, 0, sizeof eq);
    memset(&un, 0, sizeof un);
    memset(&callh, 0, sizeof callh);
    eq.kind = HX_BINARY;
    eq.op = BIN_EQ;
    un.kind = HX_UNARY;
    un.op = UN_NOT;
    callh.kind = HX_CALL;

    /* Expression statement on its own is allowed. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_stmt");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Assignment of the result is E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_assign");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    HB_stmt(b, b1, HB_st_assign(&x.f, HB_place(&x.f, b, v),
                                HB_rv_use(&x.f, x.f.t_i32,
                                          HB_op_copy(&x.f, b, t)), 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* return setjmp() (destination is the return slot) is E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_return");
    t = HB_local(&x.f, b, x.f.t_i32, "_0", LF_RET);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* A direct assignment destination (a non-temporary local) is E407 even
     * when the variable is never read afterwards. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_assign_unused");
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, v, b1, &callh));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* if setjmp() == 0: allowed (whole condition, constant comparison). */
    fix_open(&x);
    b = HB_body(&x.f, "sj_if_cmp");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    cmp = HB_local(&x.f, b, x.f.t_bool, "cmp", LF_TEMP);
    b0 = HB_block(b); b1 = HB_block(b); b2 = HB_block(b); b3 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    s = HB_st_assign(&x.f, HB_place(&x.f, b, cmp),
                     HB_rv_binary(&x.f, x.f.t_bool, (uint8_t)BIN_EQ,
                                  HB_op_copy(&x.f, b, t),
                                  HB_op_const(x.f.t_i32)), 0);
    s.org.hexpr = &eq;
    HB_stmt(b, b1, s);
    term = sj_switch(&x.f, b, cmp, b2, b3, SW_IF, &eq);
    HB_term(b, b1, term);
    HB_term(b, b2, HB_return(&x.f));
    HB_term(b, b3, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* if setjmp() == x (non-constant) and a non-whole && condition reject. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_if_badcmp");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    cmp = HB_local(&x.f, b, x.f.t_bool, "cmp", LF_TEMP);
    b0 = HB_block(b); b1 = HB_block(b); b2 = HB_block(b); b3 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    s = HB_st_assign(&x.f, HB_place(&x.f, b, cmp),
                     HB_rv_binary(&x.f, x.f.t_bool, (uint8_t)BIN_EQ,
                                  HB_op_copy(&x.f, b, t),
                                  HB_op_copy(&x.f, b, v)), 0);
    s.org.hexpr = &eq;
    HB_stmt(b, b1, s);
    term = sj_switch(&x.f, b, cmp, b2, b3, SW_IF, &eq);
    HB_term(b, b1, term);
    HB_term(b, b2, HB_return(&x.f));
    HB_term(b, b3, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* !setjmp() in a condition is allowed; a short-circuit operand is not. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_not");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    cmp = HB_local(&x.f, b, x.f.t_bool, "cmp", LF_TEMP);
    b0 = HB_block(b); b1 = HB_block(b); b2 = HB_block(b); b3 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    s = HB_st_assign(&x.f, HB_place(&x.f, b, cmp),
                     HB_rv_unary(&x.f, x.f.t_bool, (uint8_t)UN_NOT,
                                 HB_op_copy(&x.f, b, t)), 0);
    s.org.hexpr = &un;
    HB_stmt(b, b1, s);
    term = sj_switch(&x.f, b, cmp, b2, b3, SW_IF, &un);
    HB_term(b, b1, term);
    HB_term(b, b2, HB_return(&x.f));
    HB_term(b, b3, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    /* Same shape with cond != cond_whole (a &&/|| operand): E407. */
    b->blocks[b1].term.u.sw.cond = 8;
    b->blocks[b1].term.u.sw.cond_whole = 9;
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* match setjmp(): direct literal switch allowed; guard/binding not. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_match");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b); b1 = HB_block(b); b2 = HB_block(b); b3 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &callh));
    HB_term(b, b1, sj_switch(&x.f, b, t, b2, b3, SW_MATCH, &callh));
    HB_term(b, b2, HB_return(&x.f));
    HB_term(b, b3, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    /* A guard switch on a different temporary with the same scrutinee. */
    {
        SirBody *g2;
        SirLocal gt, gv;
        SirBlock g0, g1, g2b, g3, g4, g5;

        g2 = HB_body(&x.f, "sj_match_guard");
        gt = HB_local(&x.f, g2, x.f.t_i32, "t", LF_TEMP);
        gv = HB_local(&x.f, g2, x.f.t_bool, "g", LF_TEMP);
        g0 = HB_block(g2); g1 = HB_block(g2); g2b = HB_block(g2);
        g3 = HB_block(g2); g4 = HB_block(g2); g5 = HB_block(g2);
        g2->entry = g0;
        HB_term(g2, g0, sj_call(&x.f, g2, gt, g1, &callh));
        HB_term(g2, g1, sj_switch(&x.f, g2, gt, g2b, g3, SW_MATCH, &callh));
        HB_term(g2, g2b, sj_switch(&x.f, g2, gv, g4, g5, SW_MATCH, &callh));
        HB_term(g2, g3, HB_return(&x.f));
        HB_term(g2, g4, HB_return(&x.f));
        HB_term(g2, g5, HB_return(&x.f));
        HB_finish(g2);
        CHECK_EQ_INT(unsafe_run(&x.cx, g2), 1);
        expect_codes(&x, 1, 0, 0, 1);
        diags_free(x.d);
        x.d = diags_new(x.sm);
        x.cx.diags = x.d;
        /* Binding pattern copies the scrutinee into a local: E407. */
        g2->blocks[g2b].term = sj_switch(&x.f, g2, gt, g4, g5, SW_MATCH, &callh);
        HB_stmt(g2, g2b, HB_st_assign(&x.f, HB_place(&x.f, g2, gv),
                                      HB_rv_use(&x.f, x.f.t_i32,
                                                HB_op_copy(&x.f, g2, gt)), 0));
        HB_finish(g2);
        CHECK_EQ_INT(unsafe_run(&x.cx, g2), 1);
        expect_codes(&x, 1, 0, 0, 1);
    }
    fix_close(&x);
}

static void test_setjmp_transparent_and_owner(void) {
    Fix x;
    SirBody *b;
    SirLocal t, v;
    SirBlock b0, b1;
    SirStmt s;

    /* Transparent unsafe { setjmp() }: BEGIN, call, END. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_unsafe_ok");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
    {
        SirTerm ct = sj_call(&x.f, b, t, b1, NULL);

        ct.flags = 0;
        HB_term(b, b0, ct);
    }
    HB_stmt(b, b1, HB_st_unsafe(&x.f, false, 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* A temporary formed for an argument inside the transparent block is
     * part of the call and stays allowed. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_unsafe_arg");
    {
        SirLocal tmp;
        SirOperand arg[1];
        SirTerm ct;

        t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
        tmp = HB_local(&x.f, b, x.f.t_i32, "tmp", LF_TEMP);
        b0 = HB_block(b);
        b1 = HB_block(b);
        b->entry = b0;
        HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
        HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, tmp),
                                    HB_rv_use(&x.f, x.f.t_i32,
                                              HB_op_const(x.f.t_i32)), 0));
        arg[0] = HB_op_copy(&x.f, b, tmp);
        ct = HB_intrin_call(&x.f, IN_SETJMP, arg, 1,
                            HB_place(&x.f, b, t), b1, NULL, 0);
        ct.flags = 0;
        HB_term(b, b0, ct);
        HB_stmt(b, b1, HB_st_unsafe(&x.f, false, 0));
        HB_term(b, b1, HB_return(&x.f));
    }
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 0);
    expect_codes(&x, 0, 0, 0, 0);
    fix_close(&x);

    /* Extra statement in the transparent block is E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_unsafe_extra");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    v = HB_local(&x.f, b, x.f.t_i32, "v", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
    HB_stmt(b, b0, HB_st_assign(&x.f, HB_place(&x.f, b, v),
                                HB_rv_use(&x.f, x.f.t_i32,
                                          HB_op_const(x.f.t_i32)), 0));
    {
        SirTerm ct = sj_call(&x.f, b, t, b1, NULL);

        ct.flags = 0;
        HB_term(b, b0, ct);
    }
    HB_stmt(b, b1, HB_st_unsafe(&x.f, false, 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* Nested transparent unsafe blocks are E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_unsafe_nested");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
    HB_stmt(b, b0, HB_st_unsafe(&x.f, true, 0));
    {
        SirTerm ct = sj_call(&x.f, b, t, b1, NULL);

        ct.flags = 0;
        HB_term(b, b0, ct);
    }
    HB_stmt(b, b1, HB_st_unsafe(&x.f, false, 0));
    HB_stmt(b, b1, HB_st_unsafe(&x.f, false, 0));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* Owner local in a function that calls setjmp is E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_owner");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    v = HB_local(&x.f, b, HB_own(&x.f, x.f.t_i32), "o", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_term(b, b0, sj_call(&x.f, b, t, b1, &((HirExpr){ 0 })));
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    (void)v;
    fix_close(&x);

    /* defer in a function that calls setjmp is E407. */
    fix_open(&x);
    b = HB_body(&x.f, "sj_defer");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_defer_arm(&x.f, 1, 0));
    s = HB_st_assign(&x.f, HB_place(&x.f, b, t),
                     HB_rv_use(&x.f, x.f.t_i32, HB_op_const(x.f.t_i32)), 0);
    HB_stmt(b, b0, s);
    {
        SirTerm ct = HB_intrin_call(&x.f, IN_SETJMP, NULL, 0,
                                    HB_no_place(), b1, NULL, 0);

        ct.flags = SF_UNSAFE;
        HB_term(b, b0, ct);
    }
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 0, 0, 1);
    fix_close(&x);

    /* setjmp outside unsafe is E400 (position itself is fine). */
    fix_open(&x);
    b = HB_body(&x.f, "sj_e400");
    t = HB_local(&x.f, b, x.f.t_i32, "t", LF_TEMP);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    {
        SirTerm ct = HB_intrin_call(&x.f, IN_SETJMP, NULL, 0,
                                    HB_place(&x.f, b, t), b1, NULL, 0);

        ct.flags = 0;
        HB_term(b, b0, ct);
    }
    HB_term(b, b1, HB_return(&x.f));
    HB_finish(b);
    CHECK_EQ_INT(unsafe_run(&x.cx, b), 1);
    expect_codes(&x, 1, 1, 0, 0);
    fix_close(&x);
}

int main(void) {
    test_sendsync_table();
    test_unsafe_ops_table();
    test_growth_table();
    test_intrin_rules();
    test_unsafe_ops();
    test_target_features();
    test_setjmp_positions();
    test_setjmp_transparent_and_owner();
    TEST_MAIN_END();
}
