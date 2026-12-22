/* Ownership dataflow: straight line, loops, reassignment, E002/E012 (b31). */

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
    free(t->own.entry);
    free(t->own.move_site);
    diags_free(t->d);
    srcmap_free(t->sm);
    HB_free(&t->f);
}

static void fx_alloc(TFx *t, SirBody *b) {
    size_t n = (size_t)b->nblocks * b->nlocals;
    uint32_t i;

    t->own.entry = (OwnState *)calloc(n ? n : 1, sizeof *t->own.entry);
    t->own.move_site = (SirPt *)calloc(n ? n : 1, sizeof *t->own.move_site);
    for (i = 0; i < n; i++)
        t->own.move_site[i] = SIR_NONE;
}

static int fx_run(TFx *t, SirBody *b) {
    fx_alloc(t, b);
    int r = moves_run(&t->cx, b, &t->own);
    t->nerr = (uint32_t)r;
    return r;
}

static char *diag_text(TFx *t) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    diags_print(t->d, m, false);
    fclose(m);
    return buf;
}

static void expect_errs(TFx *t, int want, const char *tag) {
    if ((int)t->nerr != want) {
        char *s = diag_text(t);

        fprintf(stderr, "[%s] errs=%d want %d\n%s\n", tag, (int)t->nerr,
                want, s ? s : "");
        sc_fails++;
        free(s);
    }
}

static SirTy owner_ty(Hb *f) {
    SirTy t = HB_ty_named(f, STK_OWN, "own");

    HB_tyof(t)->needs_drop = true;
    return t;
}

static void test_straight_line(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1;

    fx_init(&t);
    b = HB_body(&t.f, "straight");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "straight use after move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + y], OS_OWNED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b1 * b->nlocals + x], 1);
    {
        char *s = diag_text(&t);

        CHECK(strstr(s, "E002") != NULL);
        CHECK(strstr(s, "moved") != NULL);
        free(s);
    }
    fx_free(&t);
}

static void test_loop_fixed_point(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    char *s;

    fx_init(&t);
    b = HB_body(&t.f, "loopmove");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    cs[0].value = 1;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3,
                             SW_WHILE, 1, 1, SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "loop move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b1 * b->nlocals + x], 4);
    s = diag_text(&t);
    CHECK(strstr(s, "E002") != NULL);
    CHECK(strstr(s, "loop") != NULL);
    CHECK(strstr(s, "back-edge") != NULL);
    free(s);
    fx_free(&t);

    /* Reassign on every path back: the header stays Owned. */
    fx_init(&t);
    b = HB_body(&t.f, "loopreassign");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    cs[0].value = 1;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3,
                             SW_WHILE, 1, 1, SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "loop reassign");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_OWNED);
    fx_free(&t);
}

static void test_reassign(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1;

    fx_init(&t);
    b = HB_body(&t.f, "reassign");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "reassign after move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_OWNED);
    fx_free(&t);
}

static void test_free_and_e012(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x;
    SirBlock b0, b1;
    char *s;

    fx_init(&t);
    b = HB_body(&t.f, "free");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_free(&t.f, HB_place(&t.f, b, x), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_free(&t.f, HB_place(&t.f, b, x), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "double free");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_FREED);
    s = diag_text(&t);
    CHECK(strstr(s, "E002") != NULL);
    free(s);
    fx_free(&t);

    fx_init(&t);
    b = HB_body(&t.f, "freegc");
    {
        SirTy gc = HB_gc(&t.f, t.f.t_i32);
        SirLocal g = HB_local(&t.f, b, gc, "g",
                              (uint16_t)(LF_VAR | LF_COPY | LF_GC_CARRYING));

        b0 = HB_block(b);
        b->entry = b0;
        HB_stmt(b, b0, HB_st_free(&t.f, HB_place(&t.f, b, g), 0));
        HB_term(b, b0, HB_return(&t.f));
        HB_finish(b);
        fx_run(&t, b);
        expect_errs(&t, 1, "free gc");
        s = diag_text(&t);
        CHECK(strstr(s, "E012") != NULL);
        free(s);
    }
    fx_free(&t);
}

static void test_e002_places(void) {
    TFx t;
    SirBody *b;
    SirTy own, st, ref_st, arr;
    SirLocal a, r, v;
    SirBlock b0;
    char *s;

    /* Q36: moving an own field out of a struct without destructuring. */
    fx_init(&t);
    own = owner_ty(&t.f);
    {
        SirTy fields[2] = { own, t.f.t_i32 };

        st = HB_struct(&t.f, fields, 2);
        HB_tyof(st)->needs_drop = true;
    }
    b = HB_body(&t.f, "fieldmove");
    {
        SirLocal s_loc = HB_local(&t.f, b, st, "s",
                                  (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));

        a = HB_local(&t.f, b, own, "a", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
        b0 = HB_block(b);
        b->entry = b0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, s_loc),
                                    HB_rv_use(&t.f, st, HB_op_const(st)), 0));
        {
            SirPlace part = HB_field(&t.f, b, HB_place(&t.f, b, s_loc), 0, st);
            SirOperand op = HB_op_move(&t.f, b, s_loc);

            op.place = part;
            op.ty = own;
            op.flags = 0;
            HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, a),
                                        HB_rv_use(&t.f, own, op), 0));
        }
        HB_term(b, b0, HB_return(&t.f));
        HB_finish(b);
        fx_run(&t, b);
        expect_errs(&t, 1, "Q36 field move");
        s = diag_text(&t);
        CHECK(strstr(s, "field") != NULL);
        free(s);
    }
    fx_free(&t);

    /* Q37: moving out of a place reached through a borrow. */
    fx_init(&t);
    own = owner_ty(&t.f);
    {
        SirTy fields[1] = { own };

        st = HB_struct(&t.f, fields, 1);
        ref_st = HB_ref(&t.f, st);
    }
    b = HB_body(&t.f, "borrowmove");
    r = HB_local(&t.f, b, ref_st, "r", LF_VAR);
    a = HB_local(&t.f, b, own, "a", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b->entry = b0;
    {
        SirPlace p = HB_place(&t.f, b, r);
        SirOperand op = HB_op_copy(&t.f, b, r);

        p = HB_deref(&t.f, b, p, ref_st);
        p = HB_field(&t.f, b, p, 0, st);
        op.place = p;
        op.ty = own;
        op.kind = SO_MOVE;
        op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, a),
                                    HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "Q37 borrowed move");
    s = diag_text(&t);
    CHECK(strstr(s, "borrow") != NULL);
    free(s);
    fx_free(&t);

    /* Q42: moving out of an indexed place. */
    fx_init(&t);
    own = owner_ty(&t.f);
    arr = HB_array(&t.f, own, 2);
    b = HB_body(&t.f, "indexmove");
    v = HB_local(&t.f, b, arr, "v", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b->entry = b0;
    {
        SirPlace p = HB_index(&t.f, b, HB_place(&t.f, b, v), a, arr);
        SirOperand op = HB_op_move(&t.f, b, v);

        op.place = p;
        op.ty = own;
        op.flags = 0;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, a),
                                    HB_rv_use(&t.f, own, op), 0));
    }
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "Q42 index move");
    s = diag_text(&t);
    CHECK(strstr(s, "indexed") != NULL);
    free(s);
    fx_free(&t);
}

static void test_destructure(void) {
    TFx t;
    SirBody *b;
    SirTy own, st;
    SirLocal s_loc, a;
    SirBlock b0, b1;

    /* A SOF_DESTRUCT part move plus ST_CONSUME is legal. */
    fx_init(&t);
    own = owner_ty(&t.f);
    {
        SirTy fields[2] = { own, t.f.t_i32 };

        st = HB_struct(&t.f, fields, 2);
        HB_tyof(st)->needs_drop = true;
    }
    b = HB_body(&t.f, "destr");
    s_loc = HB_local(&t.f, b, st, "s", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, s_loc),
                                HB_rv_use(&t.f, st, HB_op_const(st)), 0));
    {
        SirPlace part = HB_field(&t.f, b, HB_place(&t.f, b, s_loc), 0, st);
        SirOperand op = HB_op_move(&t.f, b, s_loc);

        op.place = part;
        op.ty = own;
        op.flags = SOF_DESTRUCT;
        HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, a),
                                    HB_rv_use(&t.f, own, op), 0));
        HB_stmt(b, b0, HB_st_consume(&t.f, HB_place(&t.f, b, s_loc), 0));
    }
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "destructure ok");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + s_loc], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + a], OS_OWNED);
    fx_free(&t);

    /* Q124: using the consumed source after a destructure is E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    {
        SirTy fields[1] = { own };

        st = HB_struct(&t.f, fields, 1);
        HB_tyof(st)->needs_drop = true;
    }
    b = HB_body(&t.f, "consumed");
    s_loc = HB_local(&t.f, b, st, "s", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    a = HB_local(&t.f, b, own, "a", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, s_loc),
                                HB_rv_use(&t.f, st, HB_op_const(st)), 0));
    HB_stmt(b, b0, HB_st_consume(&t.f, HB_place(&t.f, b, s_loc), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, a),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, s_loc)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "consume then use");
    fx_free(&t);
}

static void test_explicit_drop_and_intrinsics(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x;
    SirBlock b0, b1;
    SirOperand args[1];

    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "expdrop");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_drop(&t.f, HB_place(&t.f, b, x), DROP_EXPLICIT, 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "explicit drop then use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_FREED);
    fx_free(&t);

    /* IN_DROP consumes an owner (Owned -> Freed); IN_FREE releases it. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "intrdrop");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    args[0] = HB_op_move(&t.f, b, x);
    HB_term(b, b0, HB_intrin_call(&t.f, IN_DROP, args, 1, HB_no_place(), b1,
                                  NULL, 0));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "IN_DROP then use");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_FREED);
    fx_free(&t);
}

static void test_joins_and_unreachable(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];

    /* Owned + Freed -> Moved; provenance is the free site. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "joinfreed");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    cs[0].value = 1;
    cs[0].target = b1;
    HB_term(b, b0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b2,
                             SW_IF, 1, 1, SIR_NONE));
    HB_stmt(b, b1, HB_st_free(&t.f, HB_place(&t.f, b, x), 0));
    HB_term(b, b1, HB_goto(&t.f, b3));
    HB_term(b, b2, HB_goto(&t.f, b3));
    HB_stmt(b, b3, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "join Freed+Owned");
    CHECK_EQ_INT(t.own.entry[(size_t)b3 * b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.move_site[(size_t)b3 * b->nlocals + x], 2);
    fx_free(&t);

    /* An unreachable predecessor does not contribute to a join. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "unreachjoin");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 0, "unreachable predecessor");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_OWNED);
    fx_free(&t);
}

static void test_calls_and_dedupe(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, res, r;
    SirBlock b0, b1;
    SirOperand args[1];
    char *s;

    /* Call argument moves; result destination becomes Owned. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "callarg");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    res = HB_local(&t.f, b, own, "res", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    args[0] = HB_op_move(&t.f, b, x);
    HB_term(b, b0, HB_call(&t.f, HB_callee_fn(9, NULL), args, 1,
                           HB_place(&t.f, b, res), b1, NULL, 0));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, res),
                                HB_rv_use(&t.f, own, HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "call arg move");
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + x], OS_MOVED);
    CHECK_EQ_INT(t.own.entry[(size_t)b1 * b->nlocals + res], OS_OWNED);
    fx_free(&t);

    /* Repeated uses after one move site dedupe to one E002. */
    fx_init(&t);
    own = owner_ty(&t.f);
    b = HB_body(&t.f, "dedupe");
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    r = HB_local(&t.f, b, HB_ref(&t.f, own), "r", LF_VAR);
    b0 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, r),
                                HB_rv_use(&t.f, HB_ref(&t.f, own),
                                          HB_op_move(&t.f, b, x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, r),
                                HB_rv_use(&t.f, HB_ref(&t.f, own),
                                          HB_op_copy(&t.f, b, x)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, r),
                                HB_rv_use(&t.f, HB_ref(&t.f, own),
                                          HB_op_copy(&t.f, b, x)), 0));
    HB_term(b, b0, HB_return(&t.f));
    HB_finish(b);
    fx_run(&t, b);
    expect_errs(&t, 1, "dedupe uses after one move");
    s = diag_text(&t);
    CHECK(strstr(s, "E002") != NULL);
    free(s);
    fx_free(&t);
}

int main(void) {
    test_straight_line();
    test_loop_fixed_point();
    test_reassign();
    test_free_and_e012();
    test_e002_places();
    test_destructure();
    test_explicit_drop_and_intrinsics();
    test_joins_and_unreachable();
    test_calls_and_dedupe();
    TEST_MAIN_END();
}
