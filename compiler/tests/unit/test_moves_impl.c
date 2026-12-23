#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "harness.h"
#include "sirfix.h"
#include "check/own_int.h"

typedef struct TFx {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
    OwnInfo own;
    FileId fa;
    uint32_t nerr;
} TFx;

static void fx_init(TFx *t) {
    memset(t, 0, sizeof *t);
    HB_init(&t->f);
    t->sm = srcmap_new();
    {
        static const char *txt = "line1\nline2\nline3\nline4\nline5\nline6\nline7\nline8\nline9\nline10\n";
        t->fa = srcmap_add(t->sm, "a.craft", txt, strlen(txt));
    }
    t->f.at.file = t->fa;
    t->f.at.off = 0;
    t->d = diags_new(t->sm);
    HB_cx(&t->f, &t->cx, t->d);
}
static void fx_free(TFx *t) {
    free(t->own.entry); free(t->own.move_site);
    diags_free(t->d);
    srcmap_free(t->sm);
    HB_free(&t->f);
}
static void fx_own_alloc(TFx *t, SirBody *b) {
    size_t n = (size_t)b->nblocks * b->nlocals;
    t->own.entry = calloc(n ? n : 1, sizeof *t->own.entry);
    t->own.move_site = calloc(n ? n : 1, sizeof *t->own.move_site);
}
static int fx_run(TFx *t, SirBody *b) {
    fx_own_alloc(t, b);
    int r = moves_run(&t->cx, b, &t->own);
    t->nerr = (uint32_t)r;
    return r;
}
static char *diag_text(TFx *t) {
    char *buf = NULL; size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    diags_print(t->d, m, true);
    fclose(m);
    return buf;
}
static void expect_errs(TFx *t, int want, const char *tag) {
    if ((int)t->nerr != want) {
        char *s = diag_text(t);
        fprintf(stderr, "[%s] errs=%d want %d\n%s\n", tag, (int)t->nerr, want, s ? s : "");
        sc_fails++;
        free(s);
    }
}
static SirTy owner_ty(Hb *f) {
    SirTy t = HB_ty_named(f, STK_OWN, "own");
    HB_tyof(t)->needs_drop = true;
    return t;
}

static void test_straight_and_use(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "straight");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    CHECK_EQ_INT(b->npoints, 5);
    int r = fx_run(&t, b);
    expect_errs(&t, 1, "straight use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b1*b->nlocals + x], 1);
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + y], OS_OWNED);
    char *s = diag_text(&t);
    CHECK(strstr(s, "E002") != NULL);
    CHECK(strstr(s, "moved") != NULL);
    free(s);
    (void)r;
    fx_free(&t);
}

static void test_reassign(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "reassign");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "reassign");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_OWNED);
    fx_free(&t);
}

static void test_free_and_e012(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "free");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_free(&t.f, HB_place(&t.f,b,x), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_free(&t.f, HB_place(&t.f,b,x), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "double free");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_FREED);
    fx_free(&t);

    fx_init(&t);
    b = HB_body(&t.f, "freegc");
    SirTy gc = HB_gc(&t.f, t.f.t_i32);
    SirLocal g = HB_local(&t.f, b, gc, "g", (uint16_t)(LF_VAR|LF_COPY|LF_GC_CARRYING));
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_free(&t.f, HB_place(&t.f,b,g), 0));
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "free gc");
    char *s = diag_text(&t);
    CHECK(strstr(s, "E012") != NULL);
    free(s);
    fx_free(&t);
}

static void test_join(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "join");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b), b2 = HB_block(b), b3 = HB_block(b);
    SirCase cs[1];
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    cs[0].value = 1; cs[0].target = b1;
    HB_term(b, b0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b2, SW_IF, 1,1,SIR_NONE));
    HB_term(b, b1, HB_goto(&t.f, b3));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b3));
    HB_stmt(b, b3, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "join use");
    CHECK_EQ_INT(t.own.entry[(size_t)b3*b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b3*b->nlocals + x], 3); /* B0: assign P0, switch P1; B1 goto P2; B2 assign P3 */
    CHECK(own_edge_inserts_drop(OS_MOVED, OS_OWNED));
    CHECK(!own_edge_inserts_drop(OS_MOVED, OS_MOVED));
    fx_free(&t);
}

static void test_loop(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "loop");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b), b2 = HB_block(b), b3 = HB_block(b);
    SirCase cs[1];
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    cs[0].value = 1; cs[0].target = b2;
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3, SW_WHILE, 1,1,SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "loop move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b1*b->nlocals + x], 4);
    char *s = diag_text(&t);
    CHECK(strstr(s, "E002") != NULL);
    CHECK(strstr(s, "loop") != NULL);
    free(s);
    fx_free(&t);
}

static void test_loop_reassign(void) {
    TFx t; fx_init(&t);
    SirBody *b = HB_body(&t.f, "loop2");
    SirTy own = owner_ty(&t.f);
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b), b2 = HB_block(b), b3 = HB_block(b);
    SirCase cs[1];
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    cs[0].value = 1; cs[0].target = b2;
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3, SW_WHILE, 1,1,SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "loop reassign");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_OWNED);
    fx_free(&t);
}

static void test_destructure(void) {
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirTy fields[2] = { own, t.f.t_i32 };
    SirTy st = HB_struct(&t.f, fields, 2);
    HB_tyof(st)->needs_drop = true;
    SirBody *b = HB_body(&t.f, "destr");
    SirLocal s = HB_local(&t.f, b, st, "s", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    SirLocal a = HB_local(&t.f, b, own, "a", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,s), HB_rv_use(&t.f, st, HB_op_const(st)), 0));
    {
        SirPlace part = HB_field(&t.f, b, HB_place(&t.f,b,s), 0, st);
        SirOperand op = HB_op_move(&t.f, b, s);
        op.place = part;
        op.ty = own;
        op.flags = SOF_DESTRUCT;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
        HB_stmt(b, b0, HB_st_consume(&t.f, HB_place(&t.f,b,s), 0));
    }
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "destructure ok");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + s], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + a], OS_OWNED);
    fx_free(&t);

    /* Field move without SOF_DESTRUCT: E002 (Q36). */
    fx_init(&t);
    own = owner_ty(&t.f);
    fields[0] = own; fields[1] = t.f.t_i32;
    st = HB_struct(&t.f, fields, 2);
    HB_tyof(st)->needs_drop = true;
    b = HB_body(&t.f, "fieldmove");
    s = HB_local(&t.f, b, st, "s", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,s), HB_rv_use(&t.f, st, HB_op_const(st)), 0));
    {
        SirPlace part = HB_field(&t.f, b, HB_place(&t.f,b,s), 0, st);
        SirOperand op = HB_op_move(&t.f, b, s);
        op.place = part; op.ty = own; op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "field move E002");
    fx_free(&t);

    /* Drop-type destructure: E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    fields[0] = own; fields[1] = t.f.t_i32;
    {
        SirTy dst = HB_struct(&t.f, fields, 2);
        HB_tyof(dst)->needs_drop = true;
        HB_tyof(dst)->has_drop_sat = true;
        b = HB_body(&t.f, "dropdestr");
    s = HB_local(&t.f, b, dst, "s", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,s), HB_rv_use(&t.f, dst, HB_op_const(dst)), 0));
    {
        SirPlace part = HB_field(&t.f, b, HB_place(&t.f,b,s), 0, dst);
        SirOperand op = HB_op_move(&t.f, b, s);
        op.place = part; op.ty = own; op.flags = SOF_DESTRUCT;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "drop destructure");
    }
    fx_free(&t);
}

static void test_borrow_and_index(void) {
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirTy fields[1] = { own };
    SirTy st = HB_struct(&t.f, fields, 1);
    SirTy ref_st = HB_ref(&t.f, st);
    SirBody *b = HB_body(&t.f, "borrowmove");
    SirLocal r = HB_local(&t.f, b, ref_st, "r", (uint16_t)LF_VAR);
    SirLocal a = HB_local(&t.f, b, own, "a", LF_VAR);
    SirBlock b0 = HB_block(b); b->entry = b0;
    {
        SirPlace p = HB_place(&t.f,b,r);
        p = HB_deref(&t.f, b, p, ref_st);
        p = HB_field(&t.f, b, p, 0, st);
        SirOperand op = HB_op_copy(&t.f, b, r);
        op.place = p; op.ty = own; op.kind = SO_MOVE; op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "borrowed move");
    fx_free(&t);

    fx_init(&t);
    own = owner_ty(&t.f);
    SirTy arr = HB_array(&t.f, own, 2);
    b = HB_body(&t.f, "indexmove");
    SirLocal v = HB_local(&t.f, b, arr, "v", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    {
        SirPlace p = HB_index(&t.f, b, HB_place(&t.f,b,v), a, arr);
        SirOperand op = HB_op_move(&t.f, b, v);
        op.place = p; op.ty = own; op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "index move");
    fx_free(&t);
}

static void test_intrinsic_drop_free(void) {
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirBody *b = HB_body(&t.f, "intr");
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    {
        SirOperand args[1];
        args[0] = HB_op_move(&t.f, b, x);
        HB_term(b, b0, HB_intrin_call(&t.f, IN_DROP, args, 1, HB_no_place(), b1, NULL, 0));
    }
    {
        SirOperand args[1];
        args[0] = HB_op_move(&t.f, b, x);
        HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
        (void)args;
    }
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "drop then use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_FREED);
    fx_free(&t);

    fx_init(&t);
    SirTy gc = HB_gc(&t.f, t.f.t_i32);
    b = HB_body(&t.f, "intrfree");
    SirLocal g = HB_local(&t.f, b, gc, "g", (uint16_t)(LF_VAR|LF_COPY|LF_GC_CARRYING));
    b0 = HB_block(b); b->entry = b0;
    {
        SirOperand args[1];
        args[0] = HB_op_copy(&t.f, b, g);
        HB_term(b, b0, HB_intrin_call(&t.f, IN_FREE, args, 1, HB_no_place(), SIR_NONE, NULL, 0));
    }
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "intrinsic free gc");
    char *s = diag_text(&t);
    CHECK(strstr(s, "E012") != NULL);
    free(s);
    fx_free(&t);
}

static void test_unreachable(void) {
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirBody *b = HB_body(&t.f, "unreach");
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_return(&t.f));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "unreachable no errors");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_NONE);
    fx_free(&t);
}


static void test_more(void) {
    /* Parameter starts Owned; move then use is E002; scope drop after move is not. */
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirBody *b = HB_body(&t.f, "param");
    SirLocal p = HB_local(&t.f, b, own, "p", (uint16_t)(LF_ARG|LF_OWNER|LF_NEEDS_DROP));
    SirLocal q = HB_local(&t.f, b, own, "q", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0; b->nargs = 1;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,q), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,p)), 0));
    HB_stmt(b, b0, HB_st_drop(&t.f, HB_place(&t.f,b,p), DROP_SCOPE, 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,q), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,p)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "param move use; scope drop no error");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + p], OS_MOVED);
    fx_free(&t);

    /* Free after move is E002, reassign after free is Owned. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "freemove");
    SirLocal x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal y = HB_local(&t.f, b, own, "y", LF_VAR);
    b0 = HB_block(b); b1 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,y), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_stmt(b, b0, HB_st_free(&t.f, HB_place(&t.f,b,x), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "free after move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_MOVED);
    fx_free(&t);

    /* Borrow after move is E002; two uses dedupe. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "dedupe");
    x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal r = HB_local(&t.f, b, HB_ref(&t.f, own), "r", (uint16_t)LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,r), HB_rv_use(&t.f, HB_ref(&t.f, own), HB_op_move(&t.f,b,x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,r), HB_rv_use(&t.f, HB_ref(&t.f, own), HB_op_copy(&t.f,b,x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,r), HB_rv_use(&t.f, HB_ref(&t.f, own), HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "dedupe two uses same move");
    fx_free(&t);

    /* SOF_DESTRUCT through index is rejected (Q42). */
    fx_init(&t);
    own = owner_ty(&t.f);
    SirTy arr = HB_array(&t.f, own, 2);
    b = HB_body(&t.f, "destrindex");
    SirLocal v = HB_local(&t.f, b, arr, "v", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    SirLocal a = HB_local(&t.f, b, own, "a", LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,v), HB_rv_use(&t.f, arr, HB_op_const(arr)), 0));
    {
        SirPlace part = HB_index(&t.f, b, HB_place(&t.f,b,v), a, arr);
        SirOperand op = HB_op_move(&t.f, b, v);
        op.place = part; op.ty = own; op.flags = SOF_DESTRUCT;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "SOF_DESTRUCT index");
    fx_free(&t);

    /* Deref of own pointer move is Q42 E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    SirTy own_own = HB_own(&t.f, own);
    b = HB_body(&t.f, "derefmove");
    SirLocal pp = HB_local(&t.f, b, own_own, "p", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", LF_VAR);
    b0 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,pp), HB_rv_use(&t.f, own_own, HB_op_const(own_own)), 0));
    {
        SirPlace part = HB_deref(&t.f, b, HB_place(&t.f,b,pp), own_own);
        SirOperand op = HB_op_move(&t.f, b, pp);
        op.place = part; op.ty = own; op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "deref own move");
    char *s = diag_text(&t);
    CHECK(strstr(s, "dereference") != NULL);
    free(s);
    fx_free(&t);

    /* Explicit ST_DROP DROP_EXPLICIT owner -> Freed; then use E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "expdrop");
    x = HB_local(&t.f, b, own, "x", LF_VAR);
    b0 = HB_block(b); b1 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_drop(&t.f, HB_place(&t.f,b,x), DROP_EXPLICIT, 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "explicit drop use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_FREED);
    fx_free(&t);

    /* Join Freed+Owned -> Moved, provenance free site; inserted drop edge. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "joinfreed");
    x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirBlock jb0 = HB_block(b), jb1 = HB_block(b), jb2 = HB_block(b), jb3 = HB_block(b);
    SirCase cs[1];
    b->entry = jb0;
    HB_stmt(b, jb0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    cs[0].value = 1; cs[0].target = jb1;
    HB_term(b, jb0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, jb2, SW_IF, 1,1,SIR_NONE));
    HB_stmt(b, jb1, HB_st_free(&t.f, HB_place(&t.f,b,x), 0));
    HB_term(b, jb1, HB_goto(&t.f, jb3));
    HB_term(b, jb2, HB_goto(&t.f, jb3));
    HB_stmt(b, jb3, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, jb3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "join freed+owned use");
    CHECK_EQ_INT(t.own.entry[(size_t)jb3*b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)jb3*b->nlocals + x], 2); /* B1 free at P2 */
    fx_free(&t);

    /* Call dest owner Owned, arg move; successor sees both. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "calldest");
    x = HB_local(&t.f, b, own, "x", LF_VAR);
    SirLocal res = HB_local(&t.f, b, own, "res", LF_VAR);
    b0 = HB_block(b); b1 = HB_block(b); b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    {
        SirOperand args[1];
        args[0] = HB_op_move(&t.f, b, x);
        HB_term(b, b0, HB_call(&t.f, HB_callee_fn(9, NULL), args, 1, HB_place(&t.f,b,res), b1, NULL, 0));
    }
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f,b,res), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "call arg move use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + res], OS_OWNED);
    fx_free(&t);

    /* Unreachable predecessor does not contribute to join. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "unreachjoin");
    x = HB_local(&t.f, b, own, "x", LF_VAR);
    jb0 = HB_block(b); jb1 = HB_block(b); jb2 = HB_block(b);
    b->entry = jb0;
    HB_stmt(b, jb0, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, jb0, HB_goto(&t.f, jb1));
    HB_stmt(b, jb1, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_copy(&t.f,b,x)), 0));
    HB_term(b, jb1, HB_return(&t.f));
    HB_stmt(b, jb2, HB_st_assign(&t.f, HB_place(&t.f,b,x), HB_rv_use(&t.f, own, HB_op_move(&t.f,b,x)), 0));
    HB_term(b, jb2, HB_goto(&t.f, jb1));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "unreachable predecessor");
    CHECK_EQ_INT(t.own.entry[(size_t)jb1*b->nlocals + x], OS_OWNED);
    fx_free(&t);
}


static void test_variant_and_nested_drop(void) {
    /* Variant payload destructure: e#v0.0 is a legal SOF_DESTRUCT part. */
    TFx t; fx_init(&t);
    SirTy own = owner_ty(&t.f);
    SirTy pfields[1] = { own };
    HbVariant v = HB_variant(&t.f, pfields, 1);
    SirTy en = HB_enum(&t.f, &v, 1);
    HB_tyof(en)->needs_drop = true;
    SirBody *b = HB_body(&t.f, "variantdestr");
    SirLocal e = HB_local(&t.f, b, en, "e", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
    SirLocal a = HB_local(&t.f, b, own, "a", LF_VAR);
    SirBlock b0 = HB_block(b), b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,e), HB_rv_use(&t.f, en, HB_op_const(en)), 0));
    {
        SirPlace part = HB_downcast(&t.f, b, HB_place(&t.f,b,e), 0, en);
        SirOperand op = HB_op_move(&t.f, b, e);
        part = HB_field(&t.f, b, part, 0, en);
        op.place = part; op.ty = own; op.flags = SOF_DESTRUCT;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
        HB_stmt(b, b0, HB_st_consume(&t.f, HB_place(&t.f,b,e), 0));
    }
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "variant destructure");
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + e], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1*b->nlocals + a], OS_OWNED);
    fx_free(&t);

    /* Nested destructure into a field whose type implements Drop: E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    pfields[0] = own;
    v = HB_variant(&t.f, pfields, 1);
    SirTy inner = HB_struct(&t.f, pfields, 1);
    HB_tyof(inner)->needs_drop = true;
    HB_tyof(inner)->has_drop_sat = true;
    {
        SirTy outerfields[1] = { inner };
        SirTy outer = HB_struct(&t.f, outerfields, 1);
        HB_tyof(outer)->needs_drop = true;
        b = HB_body(&t.f, "nesteddrop");
        SirLocal o = HB_local(&t.f, b, outer, "o", (uint16_t)(LF_VAR|LF_OWNER|LF_NEEDS_DROP));
        a = HB_local(&t.f, b, own, "a", LF_VAR);
        b0 = HB_block(b); b->entry = b0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,o), HB_rv_use(&t.f, outer, HB_op_const(outer)), 0));
        {
            SirPlace part = HB_field(&t.f, b, HB_place(&t.f,b,o), 0, outer);
            SirOperand op = HB_op_move(&t.f, b, o);
            part = HB_field(&t.f, b, part, 0, inner);
            op.place = part; op.ty = own; op.flags = SOF_DESTRUCT;
            HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f,b,a), HB_rv_use(&t.f, own, op), 0));
        }
        HB_term(b, b0, HB_return(&t.f));
        HB_finish(b);
        fx_run(&t, b);
        expect_errs(&t, 1, "nested drop destructure");
    }
    fx_free(&t);
}

int main(void) {
    test_straight_and_use();
    test_reassign();
    test_free_and_e012();
    test_join();
    test_loop();
    test_loop_reassign();
    test_destructure();
    test_borrow_and_index();
    test_intrinsic_drop_free();
    test_unreachable();
    test_more();
    test_variant_and_nested_drop();
    TEST_MAIN_END();
}
