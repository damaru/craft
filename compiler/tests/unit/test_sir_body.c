/* Unit tests for the SIR body and place layer (src/sir/body.c, src/sir/cfg.c,
 * src/sir/place.c): constructors and arena growth, local classification,
 * place construction and overlap (including the constant-index places of
 * SI-066 / ISS-706), place_through_deref, CFG successors/predecessors, reverse
 * postorder, loop-header marking and point numbering.
 *
 * All bodies are hand-built through tests/unit/sirfix.h; no front end is
 * involved (compiler/docs/sir.md "Places", "Points and numbering"). */

#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "sir/bits.h"

/* ---- constructors ------------------------------------------------------ */

static void test_body_constructors(void) {
    Hb f;
    SirBody *b;
    SirBody *nulltv;
    Pos pos = { 3, 42 };
    SirLocal l0, l1, l2, l3;
    SirBlock b0, b1, b2;
    SirLoanInfo li;
    SirLoan loan0, loan1;
    uint32_t i;

    HB_init(&f);
    b = sir_body_new(f.a, HB_sym(&f, "f"), 7, pos, f.tv);
    CHECK(b != NULL);
    if (!b) {
        HB_free(&f);
        return;
    }
    CHECK_EQ_INT(b->name, HB_sym(&f, "f"));
    CHECK_EQ_INT(b->decl, 7);
    CHECK_EQ_INT(b->pos.file, 3);
    CHECK_EQ_INT(b->pos.off, 42);
    CHECK(b->entry == SIR_NONE);
    CHECK_EQ_INT(b->nlocals, 0);
    CHECK_EQ_INT(b->nblocks, 0);
    CHECK_EQ_INT(b->nloans, 0);
    CHECK_EQ_INT(b->npoints, 0);
    CHECK_EQ_INT(b->nargs, 0);
    CHECK_EQ_INT(b->nglobals, 0);
    CHECK_EQ_INT(b->nclosures, 0);
    CHECK_EQ_INT(b->ndefers, 0);
    CHECK(b->locals == NULL && b->blocks == NULL && b->loans == NULL);
    CHECK(b->tv == f.tv);
    CHECK(b->arena == f.a);

    /* Locals: dense ids in declaration order; bind/scope_kind default. */
    l0 = sir_new_local(b, f.t_i32, HB_sym(&f, "ret"), LF_RET, pos);
    l1 = sir_new_local(b, f.t_i32, HB_sym(&f, "a"), LF_ARG, pos);
    l2 = sir_new_local(b, f.t_bool, 0, LF_VAR, pos);
    l3 = sir_new_local(b, f.t_i64, HB_sym(&f, "t"), LF_TEMP, pos);
    CHECK_EQ_INT(l0, 0);
    CHECK_EQ_INT(l1, 1);
    CHECK_EQ_INT(l2, 2);
    CHECK_EQ_INT(l3, 3);
    CHECK_EQ_INT(b->nlocals, 4);
    CHECK_EQ_INT(b->locals[l0].flags, LF_RET);
    CHECK_EQ_INT(b->locals[l1].flags, LF_ARG);
    CHECK_EQ_INT(b->locals[l2].name, 0);
    CHECK(b->locals[l2].bind == SIR_NONE);
    CHECK_EQ_INT(b->locals[l2].scope_kind, 0);
    CHECK(b->locals[l3].ty == f.t_i64);
    CHECK_EQ_INT(b->locals[l3].pos.off, 42);

    /* Blocks: fresh ids; terminator unset (0xFF); first unset. */
    b0 = sir_new_block(b);
    b1 = sir_new_block(b);
    b2 = sir_new_block(b);
    CHECK_EQ_INT(b0, 0);
    CHECK_EQ_INT(b1, 1);
    CHECK_EQ_INT(b2, 2);
    CHECK_EQ_INT(b->nblocks, 3);
    CHECK_EQ_INT(b->blocks[b0].nstmt, 0);
    CHECK(b->blocks[b0].stmt == NULL);
    CHECK(b->blocks[b0].first == SIR_NONE);
    CHECK_EQ_INT(b->blocks[b0].flags, 0);
    CHECK_EQ_INT(b->blocks[b0].term.kind, 0xFF);
    CHECK(b->blocks[b0].term.org.hir == SIR_NONE);
    CHECK(b->blocks[b0].term.org.defer == SIR_NONE);

    /* Statements append in order and the arena vector grows past its first
     * capacity; out-of-range block ids are ignored. */
    for (i = 0; i < 40; i++)
        sir_push_stmt(b, b1, HB_st_defer_arm(&f, i, 0));
    CHECK_EQ_INT(b->blocks[b1].nstmt, 40);
    for (i = 0; i < 40; i++) {
        CHECK_EQ_INT(b->blocks[b1].stmt[i].kind, ST_DEFER_ARM);
        CHECK_EQ_INT(b->blocks[b1].stmt[i].u.id, i);
    }
    sir_push_stmt(b, 999, HB_st_defer_arm(&f, 1, 0));
    CHECK_EQ_INT(b->blocks[b1].nstmt, 40);

    /* Terminators. */
    sir_set_term(b, b2, HB_return(&f));
    CHECK_EQ_INT(b->blocks[b2].term.kind, TM_RETURN);
    sir_set_term(b, b0, HB_goto(&f, b2));
    CHECK_EQ_INT(b->blocks[b0].term.kind, TM_GOTO);
    CHECK_EQ_INT(b->blocks[b0].term.u.go, b2);
    sir_set_term(b, 999, HB_return(&f));   /* ignored */

    /* Loans: dense ids; reserve/activate always start as SIR_NONE even when
     * the caller supplies points (loan flow computes them later). */
    memset(&li, 0, sizeof li);
    li.kind = SB_MUT_2PHASE;
    li.flavor = LV_RECV;
    li.two_phase = 1;
    li.place = HB_place(&f, b, l1);
    li.reserve = 17;
    li.activate = 18;
    li.org = HB_org_at(&f, 9);
    loan0 = sir_new_loan(b, li);
    li.kind = SB_SHARED;
    li.flavor = LV_CAPTURE;
    li.two_phase = 0;
    li.place = HB_place(&f, b, l3);
    loan1 = sir_new_loan(b, li);
    CHECK_EQ_INT(loan0, 0);
    CHECK_EQ_INT(loan1, 1);
    CHECK_EQ_INT(b->nloans, 2);
    CHECK_EQ_INT(b->loans[loan0].kind, SB_MUT_2PHASE);
    CHECK_EQ_INT(b->loans[loan0].flavor, LV_RECV);
    CHECK_EQ_INT(b->loans[loan0].two_phase, 1);
    CHECK(b->loans[loan0].reserve == SIR_NONE);
    CHECK(b->loans[loan0].activate == SIR_NONE);
    CHECK_EQ_INT(b->loans[loan0].org.hir, 9);
    CHECK_EQ_INT(b->loans[loan1].kind, SB_SHARED);
    CHECK_EQ_INT(b->loans[loan1].flavor, LV_CAPTURE);

    /* A body without a TyView is valid; classification keeps only the
       declaration-site flags. */
    nulltv = sir_body_new(f.a, HB_sym(&f, "nulltv"), SIR_NONE, pos, NULL);
    l0 = sir_new_local(nulltv, f.t_i32, 0, (uint16_t)(LF_VAR | LF_OWNER | LF_COPY), pos);
    sir_classify_locals(nulltv);
    CHECK_EQ_INT(nulltv->locals[l0].flags, LF_VAR);

    HB_free(&f);
}

/* ---- local classification --------------------------------------------- */

static void test_classify_locals(void) {
    Hb f;
    SirBody *b;
    SirTy own_ty, gc_ty, mut_ty, smut_ty, dynmut_ty, held_ty, ref_ty, plain_ty;
    SirLocal l_copy, l_own, l_gc, l_mut, l_smut, l_dynmut, l_held, l_ref, l_plain, l_void;

    HB_init(&f);
    b = HB_body(&f, "classify");

    own_ty = HB_ty_named(&f, STK_OWN, "own");
    HB_tyof(own_ty)->needs_drop = true;
    gc_ty = HB_gc(&f, f.t_i32);
    mut_ty = HB_mut(&f, f.t_i32);
    smut_ty = HB_slice_mut(&f, f.t_i32);
    dynmut_ty = HB_ty_new(&f, STK_DYN_MUT);
    held_ty = HB_ty_new(&f, STK_HELD);
    ref_ty = HB_ref(&f, f.t_i32);
    plain_ty = HB_ty_new(&f, STK_STRUCT);

    /* Declaration-site flags (arg/ret/var/temp/upvar) are kept; derived
     * flags (owner, needs-drop, copy, excl-view, gc-carrying) are recomputed
     * from the TyView, so stale bits supplied by the caller are dropped. */
    l_copy = HB_local(&f, b, f.t_i32, "c", (uint16_t)(LF_VAR | LF_OWNER | LF_NEEDS_DROP | LF_COPY));
    l_own = HB_local(&f, b, own_ty, "o", (uint16_t)(LF_VAR | LF_OWNER | LF_COPY));
    l_gc = HB_local(&f, b, gc_ty, "g", (uint16_t)(LF_TEMP | LF_GC_CARRYING | LF_COPY));
    l_mut = HB_local(&f, b, mut_ty, "m", (uint16_t)LF_ARG);
    l_smut = HB_local(&f, b, smut_ty, "sm", (uint16_t)LF_ARG);
    l_dynmut = HB_local(&f, b, dynmut_ty, "dm", (uint16_t)LF_UPVAR);
    l_held = HB_local(&f, b, held_ty, "h", (uint16_t)LF_VAR);
    l_ref = HB_local(&f, b, ref_ty, "r", (uint16_t)LF_RET);
    l_plain = HB_local(&f, b, plain_ty, "p", (uint16_t)LF_VAR);
    l_void = HB_local(&f, b, f.t_void, "v", (uint16_t)LF_VAR);

    sir_classify_locals(b);

    CHECK_EQ_INT(b->locals[l_copy].flags, LF_VAR | LF_COPY);
    CHECK_EQ_INT(b->locals[l_own].flags, LF_VAR | LF_OWNER | LF_NEEDS_DROP);
    CHECK_EQ_INT(b->locals[l_gc].flags, LF_TEMP | LF_COPY | LF_GC_CARRYING);
    CHECK_EQ_INT(b->locals[l_mut].flags, LF_ARG | LF_EXCL_VIEW);
    CHECK_EQ_INT(b->locals[l_smut].flags, LF_ARG | LF_EXCL_VIEW);
    CHECK_EQ_INT(b->locals[l_dynmut].flags, LF_UPVAR | LF_EXCL_VIEW);
    CHECK_EQ_INT(b->locals[l_held].flags, LF_VAR);
    CHECK_EQ_INT(b->locals[l_ref].flags, LF_RET | LF_COPY);
    CHECK_EQ_INT(b->locals[l_plain].flags, LF_VAR);
    CHECK_EQ_INT(b->locals[l_void].flags, LF_VAR);

    /* A second call is idempotent. */
    sir_classify_locals(b);
    CHECK_EQ_INT(b->locals[l_own].flags, LF_VAR | LF_OWNER | LF_NEEDS_DROP);
    CHECK_EQ_INT(b->locals[l_gc].flags, LF_TEMP | LF_COPY | LF_GC_CARRYING);
    CHECK_EQ_INT(b->locals[l_mut].flags, LF_ARG | LF_EXCL_VIEW);

    sir_classify_locals(NULL);
    HB_free(&f);
}

/* ---- places ------------------------------------------------------------ */

static SirPlace p_const_index(Hb *f, SirBody *b, SirPlace base, uint32_t k) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_INDEX;
    pr.idx = k;
    pr.key = SIR_NONE;              /* SI-066 constant-index sentinel */
    pr.ty = f->t_i32;
    return sir_place_proj(b, base, pr);
}

static void expect_overlap(const SirPlace *a, const SirPlace *b, bool want, const char *what) {
    bool got = place_overlaps(a, b);
    bool rev = place_overlaps(b, a);

    if (got != want) {
        fprintf(stderr, "place_overlaps(%s) = %d, want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
    if (rev != got) {
        fprintf(stderr, "place_overlaps(%s) not symmetric: %d vs %d\n", what, (int)got, (int)rev);
        sc_fails++;
    }
}

static void test_places(void) {
    Hb f;
    SirBody *b;
    SirLocal x, y;
    SirPlace px, py, x0, x1, x7, xrt, xrt0, xrt1, xc0, xc1, xc0f0, xc1f0;
    SirPlace xf0, xf1, xf00, xf01, xf001, xf000, xd, xd0, xd1, xdd, xv0, xv1, xv0f0;
    SirPlace g0, g1, mal;
    uint32_t fd;

    HB_init(&f);
    b = HB_body(&f, "places");
    x = HB_local(&f, b, f.t_i32, "x", LF_VAR);
    y = HB_local(&f, b, f.t_i32, "y", LF_VAR);

    px = HB_place(&f, b, x);
    py = HB_place(&f, b, y);
    CHECK_EQ_INT(px.base, PB_LOCAL);
    CHECK_EQ_INT(px.id, x);
    CHECK_EQ_INT(px.nproj, 0);
    CHECK(px.proj == NULL);
    CHECK_EQ_INT(sir_place_root(&px), x);
    CHECK_EQ_INT(sir_place_root(&py), y);
    CHECK(sir_place_root(NULL) == SIR_NONE);

    /* sir_place_proj copies the projection list: earlier places are
     * immutable values. */
    xf0 = HB_field(&f, b, px, 0, f.t_i32);
    xf1 = HB_field(&f, b, px, 1, f.t_i32);
    xf00 = HB_field(&f, b, xf0, 0, f.t_i32);
    xf01 = HB_field(&f, b, xf0, 1, f.t_i32);
    xf001 = HB_field(&f, b, xf00, 1, f.t_i32);
    xf000 = HB_field(&f, b, xf00, 0, f.t_i32);
    CHECK_EQ_INT(px.nproj, 0);
    CHECK_EQ_INT(xf0.nproj, 1);
    CHECK_EQ_INT(xf00.nproj, 2);
    CHECK_EQ_INT(xf001.nproj, 3);
    CHECK_EQ_INT(xf0.proj[0].kind, PJ_FIELD);
    CHECK_EQ_INT(xf0.proj[0].idx, 0);
    CHECK_EQ_INT(xf00.proj[0].idx, 0);
    CHECK_EQ_INT(xf00.proj[1].idx, 0);
    CHECK_EQ_INT(xf001.proj[2].idx, 1);
    CHECK_EQ_INT(xf01.proj[1].idx, 1);
    CHECK_EQ_INT(xf000.proj[1].idx, 0);

    /* Constant indices (SI-066: key == SIR_NONE, idx == K) and run-time
     * indices (key == index local, collapsed to [*] for overlap). */
    x0 = p_const_index(&f, b, px, 0);
    x1 = p_const_index(&f, b, px, 1);
    x7 = p_const_index(&f, b, px, 7);
    xrt = HB_index(&f, b, px, x, f.t_i32);
    xrt0 = HB_field(&f, b, xrt, 0, f.t_i32);
    xrt1 = HB_field(&f, b, xrt, 1, f.t_i32);
    xc0 = p_const_index(&f, b, px, 0);
    xc1 = p_const_index(&f, b, px, 1);
    xc0f0 = HB_field(&f, b, xc0, 0, f.t_i32);
    xc1f0 = HB_field(&f, b, xc1, 0, f.t_i32);

    /* Deref and downcast projections. */
    xd = HB_deref(&f, b, px, f.t_i32);
    xd0 = HB_field(&f, b, xd, 0, f.t_i32);
    xd1 = HB_field(&f, b, xd, 1, f.t_i32);
    xdd = HB_deref(&f, b, xd, f.t_i32);
    xv0 = HB_downcast(&f, b, px, 0, f.t_i32);
    xv1 = HB_downcast(&f, b, px, 1, f.t_i32);
    xv0f0 = HB_field(&f, b, xv0, 0, f.t_i32);

    g0 = HB_place_global(&f, b, 0);
    g1 = HB_place_global(&f, b, 1);
    CHECK_EQ_INT(g0.base, PB_GLOBAL);
    CHECK_EQ_INT(sir_place_root(&g0), 0);

    /* A malformed place whose nproj is non-zero with a NULL array behaves
     * like a root (place.c place_nproj). */
    mal = sir_place_local(b, x);
    mal.nproj = 2;
    mal.proj = NULL;

    /* Table of overlap pairs (each pair is checked in both directions). */
    expect_overlap(&px, &px, true, "x / x");
    expect_overlap(&px, &py, false, "x / y");
    expect_overlap(&px, &xf0, true, "x / x.0 prefix");
    expect_overlap(&px, &xf00, true, "x / x.0.0 prefix");
    expect_overlap(&x0, &x0, true, "x[0] / x[0] constant indices");
    expect_overlap(&x0, &x1, false, "x[0] / x[1] constant indices");
    expect_overlap(&x0, &x7, false, "x[0] / x[7] constant indices");
    expect_overlap(&xf0, &xf00, true, "x.0 / x.0.0 prefix");
    expect_overlap(&xf0, &xf1, false, "x.0 / x.1 fields");
    expect_overlap(&xf00, &xf000, true, "x.0.0 / x.0.0.0 prefix");
    expect_overlap(&xf00, &xf01, false, "x.0.0 / x.0.1 fields");
    expect_overlap(&xf001, &xf000, false, "x.0.0.1 / x.0.0.0 fields");
    expect_overlap(&xf0, &xf1, false, "x.0 / x.1 fields");
    expect_overlap(&xf0, &x7, false, "x.0 / x[7] kind mismatch");
    expect_overlap(&xf0, &x1, false, "x.0 / x[1] kind mismatch");

    expect_overlap(&x0, &xrt, true, "x[0] / x[i] runtime index");
    expect_overlap(&x7, &xrt, true, "x[7] / x[i] runtime index");
    expect_overlap(&xrt, &xrt, true, "x[i] / x[j] runtime indices");
    expect_overlap(&xrt0, &xrt1, false, "x[*].0 / x[*].1 fields");
    expect_overlap(&xc0f0, &xc1f0, false, "x[0].0 / x[1].0 constant indices");
    expect_overlap(&xc0f0, &xrt0, true, "x[0].0 / x[*].0 constant vs runtime");
    expect_overlap(&xrt0, &x7, true, "x[*].0 / x[7] prefix");
    expect_overlap(&xc0, &xc0f0, true, "x[0] / x[0].0 prefix");
    expect_overlap(&xc0f0, &xc1, false, "x[0].0 / x[1] second projection differs");

    expect_overlap(&xd, &xd, true, "x.* / x.*");
    expect_overlap(&xd, &xd0, true, "x.* / x.*.0 prefix");
    expect_overlap(&xd0, &xd1, false, "x.*.0 / x.*.1 fields");
    expect_overlap(&xd, &xdd, true, "x.* / x.*.* prefix");
    expect_overlap(&xd, &xf0, false, "x.* / x.0 kind mismatch");
    expect_overlap(&xd0, &xrt0, false, "x.*.0 / x[*].0 deref vs index");

    expect_overlap(&xv0, &xv0, true, "x#v0 / x#v0");
    expect_overlap(&xv0, &xv1, false, "x#v0 / x#v1");
    expect_overlap(&xv0, &px, true, "x#v0 / x prefix");
    expect_overlap(&xv0, &xv0f0, true, "x#v0 / x#v0.0 prefix");
    expect_overlap(&xv0f0, &xv1, false, "x#v0.0 / x#v1 downcast differs");
    expect_overlap(&xv0, &xd, false, "x#v0 / x.* kind mismatch");
    expect_overlap(&xv0, &xf0, false, "x#v0 / x.0 field vs downcast");

    expect_overlap(&g0, &g0, true, "g0 / g0");
    expect_overlap(&g0, &g1, false, "g0 / g1");
    expect_overlap(&g0, &px, false, "g0 / x same id different base");
    expect_overlap(&px, &g0, false, "x / g0 same id different base");

    expect_overlap(NULL, &px, false, "NULL / x");
    expect_overlap(&px, NULL, false, "x / NULL");
    expect_overlap(NULL, NULL, false, "NULL / NULL");

    expect_overlap(&mal, &px, true, "malformed / x");
    expect_overlap(&mal, &xf00, true, "malformed / x.0.0");

    /* place_through_deref: first deref index and non-owner classification
     * (proj.ty is the type before the projection). */
    CHECK(!place_through_deref(&px, f.tv, &fd));
    CHECK(fd == SIR_NONE);
    CHECK(!place_through_deref(&xf00, f.tv, &fd));
    CHECK(fd == SIR_NONE);
    CHECK(!place_through_deref(NULL, f.tv, &fd));
    CHECK(fd == SIR_NONE);

    {
        struct { SirTy ty; bool non_owner; const char *name; } tab[] = {
            { HB_ref(&f, f.t_i32), true, "ref" },
            { HB_mut(&f, f.t_i32), true, "mut" },
            { HB_gc(&f, f.t_i32), true, "gc" },
            { HB_ptr(&f, f.t_i32), true, "ptr" },
            { HB_slice(&f, f.t_i32), true, "slice" },
            { HB_slice_mut(&f, f.t_i32), true, "slice_mut" },
            { f.t_str, true, "str" },
            { HB_ty_new(&f, STK_DYN_REF), true, "dyn_ref" },
            { HB_ty_new(&f, STK_DYN_MUT), true, "dyn_mut" },
            { HB_ty_new(&f, STK_HELD), true, "held" },
            { HB_ty_new(&f, STK_CLOSURE_REF), true, "closure_ref" },
            { HB_ty_new(&f, STK_CLOSURE_MUT), true, "closure_mut" },
            { HB_own(&f, f.t_i32), false, "own" },
            { HB_ty_new(&f, STK_DYN_OWN), false, "dyn_own" },
            { HB_ty_new(&f, STK_STRUCT), false, "struct" },
        };
        size_t i;

        for (i = 0; i < sizeof tab / sizeof tab[0]; i++) {
            SirPlace p = HB_deref(&f, b, px, tab[i].ty);
            bool got;

            fd = 99;
            got = place_through_deref(&p, f.tv, &fd);
            if (got != tab[i].non_owner || fd != 0) {
                fprintf(stderr, "place_through_deref(%s): got=%d fd=%u\n",
                        tab[i].name, (int)got, (unsigned)fd);
                sc_fails++;
            }
        }
    }

    /* First deref wins when several projections precede/follow it. */
    {
        SirPlace field_then_deref = HB_deref(&f, b, xf0, HB_ref(&f, f.t_i32));
        SirPlace deref_then_field = HB_field(&f, b, HB_deref(&f, b, px, HB_ref(&f, f.t_i32)), 0, f.t_i32);
        SirPlace dref_own = HB_deref(&f, b, px, HB_own(&f, f.t_i32));

        fd = 99;
        CHECK(place_through_deref(&field_then_deref, f.tv, &fd));
        CHECK_EQ_INT(fd, 1);
        fd = 99;
        CHECK(place_through_deref(&deref_then_field, f.tv, &fd));
        CHECK_EQ_INT(fd, 0);
        fd = 99;
        CHECK(!place_through_deref(&dref_own, f.tv, &fd));
        CHECK_EQ_INT(fd, 0);
        /* A NULL TyView classifies every deref as owner (conservative). */
        CHECK(!place_through_deref(&deref_then_field, NULL, &fd));
        CHECK_EQ_INT(fd, 0);
        /* first_deref may be NULL. */
        CHECK(place_through_deref(&deref_then_field, f.tv, NULL));
    }

    HB_free(&f);
}

/* ---- CFG: successors, predecessors, RPO -------------------------------- */

static void test_cfg_succs_preds_rpo(void) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1, b2, b3, b4, b5;
    SirCase cs[2];
    SirBlock out[8];
    uint32_t *first = NULL;
    SirBlock *list = NULL;
    SirBlock order[8];
    uint32_t n = 0;

    HB_init(&f);
    b = HB_body(&f, "cfg");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b4 = HB_block(b);
    b5 = HB_block(b);
    b->entry = b0;

    HB_term(b, b0, HB_goto(&f, b1));
    cs[0].value = 0;
    cs[0].target = b2;
    cs[1].value = 1;
    cs[1].target = b3;
    HB_term(b, b1, HB_switch(&f, HB_op_const(f.t_i32), cs, 2, b4, SW_IF, 1, 1, SIR_NONE));
    HB_term(b, b2, HB_goto(&f, b1));
    /* A non-diverging call terminator's target is an edge. */
    HB_term(b, b3, HB_call(&f, HB_callee_fn(9, NULL), NULL, 0, HB_no_place(), b4, NULL, 0));
    HB_term(b, b4, HB_return(&f));
    /* Unreachable from the entry, but still part of the graph. */
    HB_term(b, b5, HB_goto(&f, b4));

    CHECK_EQ_INT(sir_succs(b, b0, out), 1);
    CHECK_EQ_INT(out[0], b1);
    CHECK_EQ_INT(sir_succs(b, b1, out), 3);
    CHECK_EQ_INT(out[0], b2);
    CHECK_EQ_INT(out[1], b3);
    CHECK_EQ_INT(out[2], b4);
    CHECK_EQ_INT(sir_succs(b, b2, out), 1);
    CHECK_EQ_INT(out[0], b1);
    CHECK_EQ_INT(sir_succs(b, b3, out), 1);
    CHECK_EQ_INT(out[0], b4);
    CHECK_EQ_INT(sir_succs(b, b4, out), 0);
    CHECK_EQ_INT(sir_succs(b, b5, out), 1);
    CHECK_EQ_INT(out[0], b4);
    CHECK_EQ_INT(sir_succs(b, 99, out), 0);
    CHECK_EQ_INT(sir_succs(NULL, b0, out), 0);

    /* Predecessors in ascending source-block order (CSR). */
    sir_preds(b, &first, &list);
    CHECK(first != NULL);
    if (first) {
        static const uint32_t want_first[7] = { 0, 0, 2, 3, 4, 7, 7 };
        static const SirBlock want_list[7] = { 0, 2, 1, 1, 1, 3, 5 };
        uint32_t i;

        for (i = 0; i < 7; i++)
            CHECK_EQ_INT(first[i], want_first[i]);
        CHECK(list != NULL);
        if (list) {
            for (i = 0; i < 7; i++)
                CHECK_EQ_INT(list[i], want_list[i]);
        }
    }
    /* A NULL first/list request is harmless. */
    sir_preds(b, NULL, &list);
    CHECK(list == NULL);
    sir_preds(NULL, &first, &list);
    CHECK(first == NULL && list == NULL);

    /* RPO visits reachable blocks only, successors in terminator order:
       B0, B1, B3, B4, B2 (B5 is unreachable). */
    sir_rpo(b, order, &n);
    CHECK_EQ_INT(n, 5);
    if (n == 5) {
        CHECK_EQ_INT(order[0], b0);
        CHECK_EQ_INT(order[1], b1);
        CHECK_EQ_INT(order[2], b3);
        CHECK_EQ_INT(order[3], b4);
        CHECK_EQ_INT(order[4], b2);
    }

    /* No valid entry => no reachable blocks. */
    b->entry = SIR_NONE;
    sir_rpo(b, order, &n);
    CHECK_EQ_INT(n, 0);
    b->entry = 99;
    sir_rpo(b, order, &n);
    CHECK_EQ_INT(n, 0);
    sir_rpo(NULL, order, &n);
    CHECK_EQ_INT(n, 0);
    sir_rpo(b, NULL, &n);
    CHECK_EQ_INT(n, 0);

    HB_free(&f);
}

static void test_cfg_edge_cases(void) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1, b2, b3, b4, b5;
    SirCase cs[2];
    SirBlock out[4];

    HB_init(&f);
    b = HB_body(&f, "edges");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b4 = HB_block(b);
    b5 = HB_block(b);
    b->entry = b0;

    /* SIR_NONE and out-of-range switch targets are not edges. */
    cs[0].value = 0;
    cs[0].target = SIR_NONE;
    cs[1].value = 1;
    cs[1].target = 999;
    HB_term(b, b0, HB_switch(&f, HB_op_const(f.t_i32), cs, 2, SIR_NONE, SW_OTHER, 0, 0, SIR_NONE));
    HB_term(b, b1, HB_trap(&f, 0, HB_op_const(f.t_i32)));
    HB_term(b, b2, HB_return(&f));
    /* A diverging intrinsic call has no successor (target SIR_NONE). */
    HB_term(b, b3, HB_intrin_call0(&f, IN_TRAP, HB_no_place(), SIR_NONE));
    HB_term(b, b4, HB_goto(&f, b0));
    HB_term(b, b5, HB_intrin_call0(&f, IN_SLEEP, HB_no_place(), SIR_NONE));

    CHECK_EQ_INT(sir_succs(b, b0, out), 0);
    CHECK_EQ_INT(sir_succs(b, b1, out), 0);
    CHECK_EQ_INT(sir_succs(b, b2, out), 0);
    CHECK_EQ_INT(sir_succs(b, b3, out), 0);
    CHECK_EQ_INT(sir_succs(b, b4, out), 1);
    CHECK_EQ_INT(out[0], b0);
    CHECK_EQ_INT(sir_succs(b, b5, out), 0);

    /* A switch with no cases still has its otherwise edge. */
    {
        SirBody *c = HB_body(&f, "switch-else");
        SirBlock c0 = HB_block(c);
        SirBlock c1 = HB_block(c);

        c->entry = c0;
        HB_term(c, c0, HB_switch(&f, HB_op_const(f.t_i32), NULL, 0, c1, SW_IF, 0, 0, SIR_NONE));
        HB_term(c, c1, HB_return(&f));
        CHECK_EQ_INT(sir_succs(c, c0, out), 1);
        CHECK_EQ_INT(out[0], c1);
    }

    HB_free(&f);
}

/* ---- loop headers ------------------------------------------------------ */

static void test_loop_headers(void) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1, b2, b3, b4, b5, b6;
    SirCase cs[1];

    HB_init(&f);
    b = HB_body(&f, "loops");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b3 = HB_block(b);
    b4 = HB_block(b);
    b5 = HB_block(b);
    b6 = HB_block(b);
    b->entry = b0;

    HB_term(b, b0, HB_goto(&f, b1));
    cs[0].value = 0;
    cs[0].target = b2;
    HB_term(b, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b3, SW_WHILE, 2, 2, 2));
    HB_term(b, b2, HB_goto(&f, b1));            /* back edge to B1 */
    HB_term(b, b3, HB_goto(&f, b4));
    HB_term(b, b4, HB_goto(&f, b5));
    HB_term(b, b5, HB_goto(&f, b4));            /* back edge to B4 */
    HB_term(b, b6, HB_goto(&f, b5));            /* unreachable block */

    /* Existing flags are kept. */
    b->blocks[b0].flags = BF_INSERTED;
    b->blocks[b3].flags = BF_INSERTED;
    b->blocks[b5].flags = BF_LOOP_HEADER;

    sir_mark_loop_headers(b);

    CHECK_EQ_INT(b->blocks[b1].flags, BF_LOOP_HEADER);
    CHECK_EQ_INT(b->blocks[b4].flags, BF_LOOP_HEADER);
    CHECK_EQ_INT(b->blocks[b2].flags, 0);
    CHECK_EQ_INT(b->blocks[b3].flags, BF_INSERTED);
    CHECK_EQ_INT(b->blocks[b0].flags, BF_INSERTED);
    CHECK_EQ_INT(b->blocks[b5].flags, BF_LOOP_HEADER);   /* kept */
    CHECK_EQ_INT(b->blocks[b6].flags, 0);                 /* unreachable */

    /* A second pass is idempotent. */
    sir_mark_loop_headers(b);
    CHECK_EQ_INT(b->blocks[b1].flags, BF_LOOP_HEADER);
    CHECK_EQ_INT(b->blocks[b4].flags, BF_LOOP_HEADER);
    CHECK_EQ_INT(b->blocks[b3].flags, BF_INSERTED);

    /* A call target back edge also marks its target. */
    {
        SirBody *c = HB_body(&f, "call-loop");
        SirBlock c0 = HB_block(c);
        SirBlock c1 = HB_block(c);

        c->entry = c0;
        HB_term(c, c0, HB_call(&f, HB_callee_fn(1, NULL), NULL, 0, HB_no_place(), c1, NULL, 0));
        HB_term(c, c1, HB_call(&f, HB_callee_fn(2, NULL), NULL, 0, HB_no_place(), c0, NULL, 0));
        sir_mark_loop_headers(c);
        CHECK_EQ_INT(c->blocks[c0].flags, BF_LOOP_HEADER);
        CHECK_EQ_INT(c->blocks[c1].flags, 0);
    }

    /* No valid entry => nothing marked. */
    b->entry = SIR_NONE;
    sir_mark_loop_headers(b);
    CHECK_EQ_INT(b->blocks[b1].flags, BF_LOOP_HEADER);   /* unchanged */
    b->blocks[b1].flags = 0;
    b->blocks[b4].flags = 0;
    b->entry = SIR_NONE;
    sir_mark_loop_headers(b);
    CHECK_EQ_INT(b->blocks[b1].flags, 0);
    CHECK_EQ_INT(b->blocks[b4].flags, 0);
    sir_mark_loop_headers(NULL);

    HB_free(&f);
}

/* ---- numbering --------------------------------------------------------- */

static void test_numbering(void) {
    Hb f;
    SirBody *b;
    SirBlock b0, b1, b2;
    uint32_t n;

    HB_init(&f);
    b = HB_body(&f, "number");
    b0 = HB_block(b);
    b1 = HB_block(b);
    b2 = HB_block(b);
    b->entry = b0;

    HB_stmt(b, b0, HB_st_defer_arm(&f, 0, 0));
    HB_stmt(b, b0, HB_st_defer_arm(&f, 1, 0));
    HB_stmt(b, b2, HB_st_defer_arm(&f, 2, 0));
    HB_stmt(b, b2, HB_st_defer_arm(&f, 3, 0));
    HB_stmt(b, b2, HB_st_defer_arm(&f, 4, 0));
    HB_term(b, b0, HB_goto(&f, b1));
    HB_term(b, b1, HB_goto(&f, b2));
    HB_term(b, b2, HB_return(&f));

    n = sir_number(b);
    CHECK_EQ_INT(n, 8);                  /* (2+1) + (0+1) + (3+1) */
    CHECK_EQ_INT(b->npoints, 8);
    CHECK_EQ_INT(b->blocks[b0].first, 0);
    CHECK_EQ_INT(b->blocks[b1].first, 3);
    CHECK_EQ_INT(b->blocks[b2].first, 4);

    /* Adding a statement and renumbering shifts later blocks. */
    HB_stmt(b, b1, HB_st_defer_arm(&f, 9, 0));
    n = sir_number(b);
    CHECK_EQ_INT(n, 9);
    CHECK_EQ_INT(b->npoints, 9);
    CHECK_EQ_INT(b->blocks[b0].first, 0);
    CHECK_EQ_INT(b->blocks[b1].first, 3);
    CHECK_EQ_INT(b->blocks[b2].first, 5);

    /* Empty body and NULL body. */
    {
        SirBody *e = HB_body(&f, "empty");

        CHECK_EQ_INT(sir_number(e), 0);
        CHECK_EQ_INT(e->npoints, 0);
    }
    CHECK_EQ_INT(sir_number(NULL), 0);

    HB_free(&f);
}

int main(void) {
    test_body_constructors();
    test_classify_locals();
    test_places();
    test_cfg_succs_preds_rpo();
    test_cfg_edge_cases();
    test_loop_headers();
    test_numbering();
    TEST_MAIN_END();
}
