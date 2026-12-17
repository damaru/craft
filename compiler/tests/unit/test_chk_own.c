/* Ownership lattice, join provenance and loop provenance (b30). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "check/own_int.h"

static void test_join_table(void) {
    static const OwnState states[4] = { OS_NONE, OS_OWNED, OS_FREED, OS_MOVED };
    size_t i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            OwnState a = states[i], b = states[j];

            CHECK_EQ_INT(own_join(a, b), own_join_tbl[i][j]);
            CHECK_EQ_INT(own_join(a, b), own_join(b, a));
        }
    }
    CHECK_EQ_INT(own_join(OS_NONE, OS_NONE), OS_NONE);
    CHECK_EQ_INT(own_join(OS_NONE, OS_OWNED), OS_OWNED);
    CHECK_EQ_INT(own_join(OS_NONE, OS_FREED), OS_FREED);
    CHECK_EQ_INT(own_join(OS_NONE, OS_MOVED), OS_MOVED);
    CHECK_EQ_INT(own_join(OS_OWNED, OS_OWNED), OS_OWNED);
    CHECK_EQ_INT(own_join(OS_OWNED, OS_FREED), OS_MOVED);
    CHECK_EQ_INT(own_join(OS_OWNED, OS_MOVED), OS_MOVED);
    CHECK_EQ_INT(own_join(OS_FREED, OS_FREED), OS_FREED);
    CHECK_EQ_INT(own_join(OS_FREED, OS_MOVED), OS_MOVED);
    CHECK_EQ_INT(own_join(OS_MOVED, OS_MOVED), OS_MOVED);
}

static void test_state_names(void) {
    CHECK_EQ_STR(own_state_name(OS_NONE), "none");
    CHECK_EQ_STR(own_state_name(OS_OWNED), "owned");
    CHECK_EQ_STR(own_state_name(OS_FREED), "freed");
    CHECK_EQ_STR(own_state_name(OS_MOVED), "moved");
}

static void test_join_merge(void) {
    OwnState st;
    SirPt site;

    st = OS_NONE;
    site = SIR_NONE;
    CHECK(own_join_merge(&st, &site, OS_OWNED, 4));
    CHECK_EQ_INT(st, OS_OWNED);
    CHECK_EQ_INT(site, SIR_NONE);

    st = OS_OWNED;
    site = SIR_NONE;
    CHECK(own_join_merge(&st, &site, OS_MOVED, 5));
    CHECK_EQ_INT(st, OS_MOVED);
    CHECK_EQ_INT(site, 5);

    /* An Owned edge into a Moved state keeps the non-Owned provenance. */
    CHECK(!own_join_merge(&st, &site, OS_OWNED, 9));
    CHECK_EQ_INT(st, OS_MOVED);
    CHECK_EQ_INT(site, 5);

    st = OS_OWNED;
    site = SIR_NONE;
    CHECK(own_join_merge(&st, &site, OS_FREED, 7));
    CHECK_EQ_INT(st, OS_MOVED);
    CHECK_EQ_INT(site, 7);

    /* Freed + Owned = Moved, and the Freed predecessor keeps provenance. */
    st = OS_FREED;
    site = 4;
    CHECK(own_join_merge(&st, &site, OS_OWNED, 8));
    CHECK_EQ_INT(st, OS_MOVED);
    CHECK_EQ_INT(site, 4);

    /* Two non-Owned predecessors: the first one supplies provenance. */
    st = OS_MOVED;
    site = 3;
    CHECK(!own_join_merge(&st, &site, OS_FREED, 6));
    CHECK_EQ_INT(st, OS_MOVED);
    CHECK_EQ_INT(site, 3);

    st = OS_NONE;
    site = SIR_NONE;
    CHECK(own_join_merge(&st, &site, OS_FREED, 2));
    CHECK_EQ_INT(st, OS_FREED);
    CHECK_EQ_INT(site, 2);

    /* Equal states change nothing. */
    st = OS_OWNED;
    site = SIR_NONE;
    CHECK(!own_join_merge(&st, &site, OS_OWNED, 11));
    CHECK_EQ_INT(st, OS_OWNED);
    CHECK_EQ_INT(site, SIR_NONE);
    st = OS_MOVED;
    site = 1;
    CHECK(!own_join_merge(&st, &site, OS_MOVED, 12));
    CHECK_EQ_INT(site, 1);
}

static void test_edge_inserts_drop(void) {
    static const OwnState states[4] = { OS_NONE, OS_OWNED, OS_FREED, OS_MOVED };
    size_t i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            bool want = states[i] == OS_MOVED && states[j] == OS_OWNED;

            CHECK_EQ_INT(own_edge_inserts_drop(states[i], states[j]), want);
        }
    }
}

static void test_state_init(void) {
    Hb f;
    SirBody *b;
    OwnCx oc;
    OwnInfo dummy;
    OwnState st[3];
    SirPt site[3];
    SirTy own;

    HB_init(&f);
    own = HB_ty_named(&f, STK_OWN, "own");
    HB_tyof(own)->needs_drop = true;
    b = HB_body(&f, "init");
    (void)HB_local(&f, b, own, "arg", (uint16_t)(LF_ARG | LF_OWNER | LF_NEEDS_DROP));
    (void)HB_local(&f, b, own, "var", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    (void)HB_local(&f, b, f.t_i32, "copy", LF_VAR);
    b->entry = HB_block(b);
    b->nargs = 1;
    HB_term(b, b->entry, HB_return(&f));
    HB_finish(b);
    memset(&dummy, 0, sizeof dummy);
    CHECK(own_ctx_init(&oc, NULL, b, &dummy));
    own_state_init(&oc, st, site);
    CHECK_EQ_INT(st[0], OS_OWNED);
    CHECK_EQ_INT(site[0], SIR_NONE);
    CHECK_EQ_INT(st[1], OS_NONE);
    CHECK_EQ_INT(st[2], OS_NONE);
    own_ctx_free(&oc);
    HB_free(&f);
}

static void test_loop_provenance(void) {
    Hb f;
    SirBody *b;
    OwnInfo own;
    OwnCx oc;
    SirTy own_ty;
    SirLocal x, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    SirBlock header = SIR_NONE;
    size_t n;
    uint32_t i;

    HB_init(&f);
    own_ty = HB_ty_named(&f, STK_OWN, "own");
    HB_tyof(own_ty)->needs_drop = true;
    b = HB_body(&f, "loop");
    x = HB_local(&f, b, own_ty, "x", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    y = HB_local(&f, b, own_ty, "y", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP));
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b->entry = b0;
    HB_stmt(b, b0, HB_st_assign(&f, HB_place(&f, b, x),
                                HB_rv_use(&f, own_ty, HB_op_const(own_ty)), 0));
    HB_term(b, b0, HB_goto(&f, b1));
    HB_stmt(b, b1, HB_st_assign(&f, HB_place(&f, b, y),
                                HB_rv_use(&f, own_ty, HB_op_copy(&f, b, x)), 0));
    cs[0].value = 1;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b3,
                             SW_WHILE, 1, 1, SIR_NONE));
    HB_stmt(b, b2, HB_st_assign(&f, HB_place(&f, b, y),
                                HB_rv_use(&f, own_ty, HB_op_move(&f, b, x)), 0));
    HB_term(b, b2, HB_goto(&f, b1));
    HB_term(b, b3, HB_return(&f));
    HB_finish(b);

    n = (size_t)b->nblocks * b->nlocals;
    own.entry = (OwnState *)calloc(n, sizeof *own.entry);
    own.move_site = (SirPt *)calloc(n, sizeof *own.move_site);
    for (i = 0; i < n; i++)
        own.move_site[i] = SIR_NONE;
    (void)moves_run(NULL, b, &own);
    CHECK(own_ctx_init(&oc, NULL, b, &own));
    CHECK_EQ_INT(own.entry[(size_t)b1 * b->nlocals + x], OS_MOVED);
    CHECK(own_loop_provenance(&oc, x, own.move_site[(size_t)b1 * b->nlocals + x],
                              &header));
    CHECK_EQ_INT(header, b1);
    CHECK(!own_loop_provenance(&oc, x, SIR_NONE, &header));
    CHECK_EQ_INT(header, SIR_NONE);
    CHECK(!own_loop_provenance(&oc, y, own.move_site[(size_t)b1 * b->nlocals + x],
                               &header));
    own_ctx_free(&oc);
    free(own.entry);
    free(own.move_site);
    HB_free(&f);
}

int main(void) {
    test_join_table();
    test_state_names();
    test_join_merge();
    test_edge_inserts_drop();
    test_state_init();
    test_loop_provenance();
    TEST_MAIN_END();
}
