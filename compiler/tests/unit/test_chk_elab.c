/* Static drop elaboration: deletion, edge splitting, counts, renumbering and
 * verification (b32). */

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
    t->f.at.off = 5;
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

static char *diag_text(TFx *t) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    diags_print(t->d, m, false);
    fclose(m);
    return buf;
}

static char *explain_text(const SirBody *b) {
    char *buf = NULL;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);

    explain_drops(m, b);
    fclose(m);
    return buf;
}

static SirTy owner_ty(Hb *f) {
    SirTy t = HB_ty_named(f, STK_OWN, "own");

    HB_tyof(t)->needs_drop = true;
    return t;
}

static uint32_t count_drops(const SirBody *b, int *inserted) {
    uint32_t i, j, n = 0;

    if (inserted)
        *inserted = 0;
    for (i = 0; i < b->nblocks; i++) {
        for (j = 0; j < b->blocks[i].nstmt; j++) {
            const SirStmt *s = &b->blocks[i].stmt[j];

            if (s->kind != ST_DROP)
                continue;
            n++;
            if (inserted && s->u.drop.dk == DROP_INSERTED)
                (*inserted)++;
        }
    }
    return n;
}

static void test_delete_and_renumber(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1;
    char *out;
    uint32_t drops, j;

    fx_init(&t);
    b = HB_body(&t.f, "del");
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
    HB_stmt(b, b0, HB_st_drop(&t.f, HB_place(&t.f, b, x), DROP_SCOPE, 0));
    HB_stmt(b, b0, HB_st_drop(&t.f, HB_place(&t.f, b, y), DROP_SCOPE, 0));
    HB_term(b, b0, HB_goto(&t.f, b1));
    HB_term(b, b1, HB_return(&t.f));
    HB_finish(b);
    CHECK_EQ_INT(b->npoints, 6);
    fx_alloc(&t, b);
    (void)moves_run(&t.cx, b, &t.own);
    CHECK_EQ_INT(elab_run(&t.cx, b, &t.own), 0);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    drops = count_drops(b, NULL);
    CHECK_EQ_INT(drops, 1);
    CHECK_EQ_INT(b->blocks[b0].nstmt, 3);
    CHECK_EQ_INT(b->npoints, 5);
    /* The surviving drop is y's, now at P2. */
    for (j = 0; j < b->blocks[b0].nstmt; j++) {
        const SirStmt *s = &b->blocks[b0].stmt[j];

        if (s->kind == ST_DROP) {
            CHECK_EQ_INT(s->u.drop.dk, DROP_SCOPE);
            CHECK_EQ_INT(s->u.drop.place.id, y);
            CHECK_EQ_INT(b->blocks[b0].first + j, 2);
        }
    }
    out = explain_text(b);
    CHECK(strstr(out, "drop scope _1 in del P2") != NULL);
    free(out);
    fx_free(&t);
}

static void test_join_insertion(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    char *dt, *out;
    int inserted = 0;
    uint32_t j, found = 0;

    fx_init(&t);
    b = HB_body(&t.f, "join");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    cs[0].value = 1;
    cs[0].target = b1;
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b2,
                             SW_IF, 1, 1, SIR_NONE));
    HB_stmt(b, b1, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b1, HB_goto(&t.f, b3));
    HB_term(b, b2, HB_goto(&t.f, b3));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_alloc(&t, b);
    (void)moves_run(&t.cx, b, &t.own);
    CHECK_EQ_INT(elab_run(&t.cx, b, &t.own), 0);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    CHECK_EQ_INT(count_drops(b, &inserted), 1);
    CHECK_EQ_INT(inserted, 1);
    CHECK_EQ_INT(b->blocks[b2].nstmt, 1);
    for (j = 0; j < b->blocks[b2].nstmt; j++) {
        const SirStmt *s = &b->blocks[b2].stmt[j];

        if (s->kind == ST_DROP && s->u.drop.dk == DROP_INSERTED &&
            s->u.drop.place.id == x)
            found++;
    }
    CHECK_EQ_INT(found, 1);
    dt = diag_text(&t);
    CHECK(strstr(dt, "implicit_drop") != NULL);
    CHECK(strstr(dt, "inserted at end of branch") != NULL);
    free(dt);
    out = explain_text(b);
    CHECK(strstr(out, "drop inserted _0 in join") != NULL);
    free(out);
    fx_free(&t);
}

static void test_critical_edge_split(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3, b4;
    SirCase cs1[1], cs2[1];
    uint32_t oldn, j, found = 0;

    fx_init(&t);
    b = HB_body(&t.f, "crit");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b4 = HB_block(b);
    cs1[0].value = 1;
    cs1[0].target = b1;
    cs2[0].value = 1;
    cs2[0].target = b3;
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs1, 1, b2,
                             SW_IF, 1, 1, SIR_NONE));
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs2, 1, b4,
                             SW_IF, 1, 1, SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b3));
    HB_term(b, b3, HB_return(&t.f));
    HB_term(b, b4, HB_return(&t.f));
    HB_finish(b);
    oldn = b->nblocks;
    fx_alloc(&t, b);
    (void)moves_run(&t.cx, b, &t.own);
    CHECK_EQ_INT(elab_run(&t.cx, b, &t.own), 0);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    CHECK_EQ_INT(b->nblocks, oldn + 1);
    if (b->nblocks == oldn + 1) {
        SirBlock nb = oldn;

        CHECK((b->blocks[nb].flags & BF_INSERTED) != 0);
        CHECK_EQ_INT(b->blocks[nb].term.kind, TM_GOTO);
        CHECK_EQ_INT(b->blocks[nb].term.u.go, b3);
        CHECK_EQ_INT(b->blocks[nb].nstmt, 1);
        for (j = 0; j < b->blocks[nb].nstmt; j++)
            if (b->blocks[nb].stmt[j].kind == ST_DROP &&
                b->blocks[nb].stmt[j].u.drop.dk == DROP_INSERTED)
                found++;
        CHECK_EQ_INT(found, 1);
        /* The split block inherits the predecessor's exit state. */
        CHECK_EQ_INT(t.own.entry[(size_t)nb * b->nlocals + x], OS_OWNED);
        /* The predecessor's critical edge now targets the split block. */
        CHECK_EQ_INT(b->blocks[b1].term.u.sw.cases[0].target, nb);
        CHECK_EQ_INT(b->blocks[b1].term.u.sw.otherwise, b4);
    }
    fx_free(&t);
}

static void test_multiple_drops_reverse_order(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];

    fx_init(&t);
    b = HB_body(&t.f, "order");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    cs[0].value = 1;
    cs[0].target = b1;
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_stmt(b, b0, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    HB_term(b, b0, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b2,
                             SW_IF, 1, 1, SIR_NONE));
    HB_term(b, b1, HB_goto(&t.f, b3));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, x),
                                HB_rv_use(&t.f, own, HB_op_const(own)), 0));
    /* Both x and y are moved on the else branch via free. */
    HB_stmt(b, b2, HB_st_free(&t.f, HB_place(&t.f, b, x), 0));
    HB_stmt(b, b2, HB_st_free(&t.f, HB_place(&t.f, b, y), 0));
    HB_term(b, b2, HB_goto(&t.f, b3));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    fx_alloc(&t, b);
    (void)moves_run(&t.cx, b, &t.own);
    CHECK_EQ_INT(elab_run(&t.cx, b, &t.own), 0);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    CHECK_EQ_INT(b->blocks[b1].nstmt, 2);
    if (b->blocks[b1].nstmt == 2) {
        CHECK_EQ_INT(b->blocks[b1].stmt[0].kind, ST_DROP);
        CHECK_EQ_INT(b->blocks[b1].stmt[1].kind, ST_DROP);
        CHECK_EQ_INT(b->blocks[b1].stmt[0].u.drop.place.id, y);
        CHECK_EQ_INT(b->blocks[b1].stmt[1].u.drop.place.id, x);
    }
    fx_free(&t);
}

static void test_implicit_entry_edge(void) {
    TFx t;
    SirBody *b;
    SirTy own;
    SirLocal x, y;
    SirBlock b1, b2, b3;
    SirCase cs[1];
    uint32_t oldn, j, found = 0;
    char *out;

    fx_init(&t);
    b = HB_body(&t.f, "entryloop");
    own = owner_ty(&t.f);
    x = HB_local(&t.f, b, own, "x",
                 (uint16_t)(LF_ARG | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&t.f, b, own, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    cs[0].value = 1;
    cs[0].target = b2;
    b->entry = b1;
    b->nargs = 1;
    HB_term(b, b1, HB_switch(&t.f, HB_op_const(t.f.t_bool), cs, 1, b3,
                             SW_WHILE, 1, 1, SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&t.f, HB_place(&t.f, b, y),
                                HB_rv_use(&t.f, own, HB_op_move(&t.f, b, x)), 0));
    HB_term(b, b2, HB_goto(&t.f, b1));
    HB_term(b, b3, HB_return(&t.f));
    HB_finish(b);
    oldn = b->nblocks;
    fx_alloc(&t, b);
    (void)moves_run(&t.cx, b, &t.own);
    CHECK_EQ_INT(elab_run(&t.cx, b, &t.own), 0);
    CHECK_EQ_INT(sir_verify(b, NULL), 0);
    CHECK_EQ_INT(b->nblocks, oldn + 1);
    if (b->nblocks == oldn + 1) {
        SirBlock nb = oldn;

        CHECK_EQ_INT(b->entry, nb);
        CHECK((b->blocks[nb].flags & BF_INSERTED) != 0);
        CHECK_EQ_INT(b->blocks[nb].term.kind, TM_GOTO);
        CHECK_EQ_INT(b->blocks[nb].term.u.go, b1);
        for (j = 0; j < b->blocks[nb].nstmt; j++)
            if (b->blocks[nb].stmt[j].kind == ST_DROP &&
                b->blocks[nb].stmt[j].u.drop.dk == DROP_INSERTED &&
                b->blocks[nb].stmt[j].u.drop.place.id == x)
                found++;
        CHECK_EQ_INT(found, 1);
        CHECK_EQ_INT(t.own.entry[(size_t)nb * b->nlocals + x], OS_OWNED);
    }
    out = explain_text(b);
    CHECK(strstr(out, "drop inserted _0 in entryloop") != NULL);
    free(out);
    fx_free(&t);
}

int main(void) {
    test_delete_and_renumber();
    test_join_insertion();
    test_critical_edge_split();
    test_multiple_drops_reverse_order();
    test_implicit_entry_edge();
    TEST_MAIN_END();
}
