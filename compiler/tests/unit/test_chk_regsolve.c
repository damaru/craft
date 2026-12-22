#define _POSIX_C_SOURCE 200809L
/* M5c c16/c17/c22 unit checks: the outlives solver and universal regions
 * (src/check/regsolve.c, src/check/univ.c, src/check/regvars.c,
 * src/check/regdiag.c).  Covers the fixed point, deduplication, cycles,
 * universal justification and the first-cause explanation chain. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "base/codes.h"
#include "diag.h"
#include "srcmap.h"
#include "check/region.h"
#include "check/regvars.h"
#include "check/univ.h"

static void val_init(Arena *a, Bits **val, uint32_t nvars, uint32_t nelem) {
    uint32_t i;

    *val = (Bits *)arena_alloc(a, (size_t)(nvars ? nvars : 1u) * sizeof **val);
    for (i = 0; i < nvars; i++)
        (*val)[i] = *bits_new(a, nelem);
}

static void test_solver_fixed_point_dedup(void) {
    Arena *a = arena_new();
    Bits *val;
    Outlives c[6];
    RegionCx rcx;

    memset(&rcx, 0, sizeof rcx);
    val_init(a, &val, 4, 4);
    bits_set(&val[3], 1);
    memset(c, 0, sizeof c);
    c[0].longer = 2; c[0].shorter = 3; c[0].at = 10; c[0].reason = RS_ASSIGN;
    c[1].longer = 1; c[1].shorter = 2; c[1].at = 11; c[1].reason = RS_CALL;
    c[2].longer = 0; c[2].shorter = 1; c[2].at = 12; c[2].reason = RS_RETURN;
    c[3].longer = 1; c[3].shorter = 2; c[3].at = 13; c[3].reason = RS_LIVE;  /* duplicate */
    c[4].longer = 7; c[4].shorter = 0; c[4].at = 14; c[4].reason = RS_STORE; /* out of range */
    c[5].longer = 0; c[5].shorter = 7; c[5].at = 15; c[5].reason = RS_BOUND; /* out of range */
    rcx.nvars = 4;
    rcx.nelem = 4;
    rcx.val = val;
    rcx.cons.v = c;
    rcx.cons.n = 6;
    rcx.cons.cap = 6;

    CHECK_EQ_INT(regions_solve(&rcx), 0);
    CHECK_EQ_INT(rcx.cons.n, 3);
    CHECK_EQ_INT(rcx.cons.v[1].at, 11);
    CHECK_EQ_INT(rcx.cons.v[1].reason, RS_CALL);
    for (uint32_t i = 0; i < 4; i++) {
        CHECK(bits_test(&val[i], 1));
        CHECK(!bits_test(&val[i], 0));
    }

    /* A second solve propagates newly seeded elements through the retained
       deduplicated constraint list. */
    bits_set(&val[3], 2);
    CHECK_EQ_INT(regions_solve(&rcx), 0);
    for (uint32_t i = 0; i < 4; i++)
        CHECK(bits_test(&val[i], 2));

    /* Degenerate cases. */
    {
        RegionCx z;

        memset(&z, 0, sizeof z);
        CHECK_EQ_INT(regions_solve(&z), 0);       /* no variables */
        z.nvars = 2;
        z.val = NULL;
        CHECK_EQ_INT(regions_solve(&z), 1);       /* no value table */
    }
    arena_free(a);
}

static void test_solver_cycles(void) {
    Arena *a = arena_new();
    Bits *val;
    Outlives c[5];
    RegionCx rcx;

    memset(&rcx, 0, sizeof rcx);
    val_init(a, &val, 4, 3);
    memset(c, 0, sizeof c);
    /* 0 <-> 1 seeded in 1; 2 <-> 3 with no seed stays empty. */
    c[0].longer = 0; c[0].shorter = 1; c[0].reason = RS_ASSIGN;
    c[1].longer = 1; c[1].shorter = 0; c[1].reason = RS_CALL;
    c[2].longer = 2; c[2].shorter = 3; c[2].reason = RS_LIVE;
    c[3].longer = 3; c[3].shorter = 2; c[3].reason = RS_LIVE;
    bits_set(&val[1], 0);
    rcx.nvars = 4;
    rcx.nelem = 3;
    rcx.val = val;
    rcx.cons.v = c;
    rcx.cons.n = 4;
    rcx.cons.cap = 5;

    CHECK_EQ_INT(regions_solve(&rcx), 0);
    CHECK(bits_test(&val[0], 0));
    CHECK(bits_test(&val[1], 0));
    CHECK(!bits_test(&val[2], 0));
    CHECK(!bits_test(&val[3], 0));
    CHECK_EQ_INT(bits_count(&val[0]), 1);
    CHECK_EQ_INT(bits_count(&val[1]), 1);

    /* A self-loop is harmless and converges. */
    {
        Outlives self;

        memset(&self, 0, sizeof self);
        self.longer = 0; self.shorter = 0; self.reason = RS_BOUND;
        rcx.cons.v[rcx.cons.n++] = self;
        CHECK_EQ_INT(regions_solve(&rcx), 0);
        CHECK(bits_test(&val[0], 0));
        CHECK(!bits_test(&val[2], 0));
    }
    arena_free(a);
}

static Sym sym_of(Hb *f, const char *s) {
    return HB_sym(f, s);
}

static void test_universal_regions(void) {
    Hb f;
    CheckCx cx;
    RegionCx rcx;
    SirBody *b;
    SirSig *sig;
    Sym names[3];
    SigBound bd[1], im[1];
    SirBlock blk0, blk1;
    uint32_t npoints, e1, e2, e3, e4;

    HB_init(&f);
    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    b = HB_body(&f, "univ");
    sig = (SirSig *)arena_alloc(f.a, sizeof *sig);
    memset(sig, 0, sizeof *sig);
    names[0] = sym_of(&f, "a");
    names[1] = sym_of(&f, "b");
    names[2] = sym_of(&f, "c");
    sig->life_name = names;
    sig->nlife = 3;
    bd[0].longer = 1; bd[0].shorter = 0;    /* b: a */
    im[0].longer = 2; im[0].shorter = 1;    /* c: b, implied */
    sig->bound = bd;
    sig->nbound = 1;
    sig->implied = im;
    sig->nimplied = 1;
    b->sig = sig;

    blk0 = HB_block(b);
    blk1 = HB_block(b);
    b->entry = blk0;
    HB_term(b, blk0, HB_goto(&f, blk1));
    HB_term(b, blk1, HB_return(&f));
    HB_finish(b);
    npoints = b->npoints;
    CHECK_EQ_INT(npoints, 2);

    rcx.body = b;
    regions_alloc(&rcx, &cx);
    CHECK_EQ_INT(rcx.nuniv, 3);
    CHECK_EQ_INT(rcx.nelem, npoints + 3);
    CHECK_EQ_INT(rcx.nvars, 4);
    CHECK_EQ_INT(univ_count(sig), 3);

    e1 = npoints;       /* end(a), universal 1 */
    e2 = npoints + 1;   /* end(b), universal 2 */
    e3 = npoints + 2;   /* end(c), universal 3 */
    e4 = e3;
    CHECK_EQ_INT(univ_end_elem(&rcx, 1), e1);
    CHECK_EQ_INT(univ_end_elem(&rcx, 2), e2);
    CHECK_EQ_INT(univ_end_elem(&rcx, 3), e3);
    CHECK_EQ_INT(univ_end_elem(&rcx, 0), SIR_NONE);
    CHECK_EQ_INT(univ_end_elem(&rcx, 4), SIR_NONE);
    CHECK_EQ_INT(univ_end_var(&rcx, e1), 1);
    CHECK_EQ_INT(univ_end_var(&rcx, e3), 3);
    CHECK_EQ_INT(univ_end_var(&rcx, 0), SIR_NONE);
    CHECK_EQ_INT(univ_end_var(&rcx, e4), 3);
    CHECK_EQ_INT(univ_end_var(&rcx, npoints + 3), SIR_NONE);
    CHECK_EQ_INT(univ_life_var(&rcx, 2), 3);
    CHECK_EQ_INT(univ_life_var(&rcx, 3), SIR_NONE);
    CHECK_EQ_INT(univ_name_var(&rcx, names[0]), 1);
    CHECK_EQ_INT(univ_name_var(&rcx, names[1]), 2);
    CHECK_EQ_INT(univ_name_var(&rcx, names[2]), 3);
    CHECK_EQ_INT(univ_name_var(&rcx, HB_sym(&f, "zz")), SIR_NONE);
    CHECK_EQ_INT(univ_name_var(&rcx, 0), SIR_NONE);

    /* static contains every element. */
    CHECK_EQ_INT(bits_count(&rcx.val[0]), (int)rcx.nelem);
    for (uint32_t i = 0; i < rcx.nelem; i++)
        CHECK(bits_test(&rcx.val[0], i));

    /* a: own end only; b: end(a) and end(b); c: end(a), end(b), end(c). */
    CHECK(bits_test(&rcx.val[1], 0));
    CHECK(bits_test(&rcx.val[1], 1));
    CHECK(bits_test(&rcx.val[1], e1));
    CHECK(!bits_test(&rcx.val[1], e2));
    CHECK(!bits_test(&rcx.val[1], e3));
    CHECK(bits_test(&rcx.val[2], e1));
    CHECK(bits_test(&rcx.val[2], e2));
    CHECK(!bits_test(&rcx.val[2], e3));
    CHECK(bits_test(&rcx.val[3], e1));
    CHECK(bits_test(&rcx.val[3], e2));
    CHECK(bits_test(&rcx.val[3], e3));

    CHECK(univ_declared_outlives(&rcx, 3, 1));     /* c: a by closure */
    CHECK(univ_declared_outlives(&rcx, 3, 2));
    CHECK(univ_declared_outlives(&rcx, 2, 1));
    CHECK(univ_declared_outlives(&rcx, 2, 2));
    CHECK(!univ_declared_outlives(&rcx, 1, 2));
    CHECK(univ_declared_outlives(&rcx, 0, 3));     /* static outlives all */
    CHECK(!univ_declared_outlives(&rcx, 2, 0));
    CHECK(!univ_declared_outlives(&rcx, 5, 1));
    CHECK(univ_justified(&rcx, 3, e3));
    CHECK(univ_justified(&rcx, 2, e1));
    CHECK(!univ_justified(&rcx, 1, e2));
    CHECK(!univ_justified(&rcx, 1, e3));
    CHECK(univ_justified(&rcx, 1, 0));
    CHECK(univ_justified(&rcx, 0, e3));
    CHECK(!univ_justified(&rcx, 4, 0));
    CHECK(!univ_justified(&rcx, 2, npoints + 4));

    /* The declared check does not change after solving: a constraint that
       puts an unjustified end marker into a universal is still unjustified
       (the universal check is against the declaration closure). */
    {
        Outlives c;

        memset(&c, 0, sizeof c);
        c.longer = 1; c.shorter = 3; c.reason = RS_BOUND;   /* a: c (undeclared) */
        rcx.cons.v = &c;
        rcx.cons.n = 1;
        rcx.cons.cap = 1;
        CHECK_EQ_INT(regions_solve(&rcx), 0);
        CHECK(bits_test(&rcx.val[1], e3));
        CHECK(!univ_justified(&rcx, 1, e3));
    }
    HB_free(&f);
}

static void test_chain_explain(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0;
    SirStmt s0, s1;
    Arena *a;
    RegionCx rcx;
    Outlives cons[3];
    Bits *val;
    SrcMap *sm;
    Diags *d;
    DiagId id;
    FileId fa;
    char *buf = NULL;
    size_t len = 0;
    FILE *m;
    const char *seed, *flow1, *last;

    HB_init(&f);
    sm = srcmap_new();
    {
        static const char *txt = "line1\nline2\nline3\nline4\nline5\nline6\nline7\nline8\n";
        fa = srcmap_add(sm, "a.craft", txt, strlen(txt));
    }
    f.at.file = fa;
    ref_ty = HB_ref(&f, f.t_i32);
    {
        SirSlot sl = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);

        HB_set_slots(&f, ref_ty, &sl, 1, NULL);
    }
    body = HB_body(&f, "chain");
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
    s1.org.pos.off = 12;
    HB_stmt(body, b0, s0);
    HB_stmt(body, b0, s1);
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    a = f.a;
    memset(&rcx, 0, sizeof rcx);
    rcx.body = body;
    rcx.nvars = 5;
    rcx.nelem = body->npoints;
    val_init(a, &val, 5, body->npoints);
    rcx.val = val;
    bits_set(&val[2], 0);                   /* liveness seed in r's slot */
    memset(cons, 0, sizeof cons);
    cons[0].longer = 1; cons[0].shorter = 2; cons[0].at = 0; cons[0].reason = RS_CALL;
    cons[1].longer = 3; cons[1].shorter = 1; cons[1].at = 1; cons[1].reason = RS_ASSIGN;
    cons[2].longer = 4; cons[2].shorter = 3; cons[2].at = 0; cons[2].reason = RS_CAPTURE;
    rcx.cons.v = cons;
    rcx.cons.n = 3;
    rcx.cons.cap = 3;
    CHECK_EQ_INT(regions_solve(&rcx), 0);
    CHECK(bits_test(&val[4], 0));

    d = diags_new(sm);
    id = diag_add(d, SEV_ERROR, E_001, (Pos){ fa, 6 }, "borrow conflict");
    region_explain(&rcx, 4, 0, id, d);
    m = open_memstream(&buf, &len);
    diags_print(d, m, true);
    fclose(m);
    CHECK(buf != NULL);
    if (buf) {
        seed = strstr(buf, "the value is live here");
        flow1 = strstr(buf, "region r1 contains r2: the region flows into this call");
        last = strstr(buf, "region r4 contains r3: the region flows into this closure capture");
        CHECK(seed != NULL);
        CHECK(flow1 != NULL);
        CHECK(last != NULL);
        CHECK(strstr(buf, "the region flows through this assignment") != NULL);
        if (seed && flow1 && last)
            CHECK(seed < flow1 && flow1 < last);
    }
    free(buf);
    diags_free(d);
    srcmap_free(sm);
    HB_free(&f);
}

int main(void) {
    test_solver_fixed_point_dedup();
    test_solver_cycles();
    test_universal_regions();
    test_chain_explain();
    TEST_MAIN_END();
}
