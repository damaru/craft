/* M5c c14/c16/c17/c18 unit checks: signature cache/instantiation, universal
 * regions, the outlives solver and region-variable allocation. */

#include "harness.h"

#include "sirfix.h"

#include "check/region.h"
#include "check/regvars.h"
#include "check/sigcache.h"
#include "check/univ.h"

#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/types.h"
#include "sir/intrin.h"
#include "syntax/ast.h"

static SirSlot slot_of(uint8_t kind, uint32_t id) {
    return HB_slot(kind, (uint8_t)SV_CO, id);
}

void test_sig_of_cache(void) {
    Arena *ar = arena_new();
    Interner *in = intern_new();
    Sema sema;
    HirUnit unit;
    HirDef def;
    Node ast;
    Type fnty;
    HirDef *items[1];
    HirUnit *units[1];
    CheckCx cx;
    const SirSig *s1, *s2;

    memset(&sema, 0, sizeof sema);
    memset(&unit, 0, sizeof unit);
    memset(&def, 0, sizeof def);
    memset(&ast, 0, sizeof ast);
    memset(&fnty, 0, sizeof fnty);
    memset(&cx, 0, sizeof cx);
    def.kind = DK_FN;
    def.name = intern(in, "f", 1);
    def.ast = &ast;
    ast.kind = NK_FN;
    ast.id = 4242;
    fnty.kind = TY_FN;
    items[0] = &def;
    unit.items.v = items;
    unit.items.n = 1;
    units[0] = &unit;
    sema.arena = ar;
    sema.in = in;
    sema.units = units;
    sema.nunits = 1;
    cx.sema = &sema;
    cx.sigs = map_new_ptr();

    s1 = sig_of(&cx, 4242);
    CHECK(s1 != NULL);
    CHECK_EQ_INT(map_count(cx.sigs), 1);
    s2 = sig_of(&cx, 4242);
    CHECK(s2 == s1);
    CHECK_EQ_INT(map_count(cx.sigs), 1);
    CHECK(sig_of(&cx, 777) == NULL);
    CHECK(sig_of(&cx, 777) == NULL);
    CHECK_EQ_INT(map_count(cx.sigs), 2);
    CHECK(sig_of(&cx, 0) == NULL);

    map_free(cx.sigs);
    intern_free(in);
    arena_free(ar);
}

void test_sig_instantiate(void) {
    Hb f;
    CheckCx cx;
    RegionCx rcx;
    SirSig sig;
    SirSig sig0;
    SirTy targ, targs[1];
    SirSlot tslots[2];
    SigSlot p0[1], p1[1], rs[3];
    SigSlots pslots[2];
    SigBound bd[1], im[1];
    Sym names[2];
    SirCallee cal;
    CallInst ci1, ci2;

    HB_init(&f);
    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    rcx.body = HB_body(&f, "caller");

    targ = HB_ref(&f, f.t_i32);
    tslots[0] = slot_of((uint8_t)SRK_ELIDED, 0);
    tslots[1] = slot_of((uint8_t)SRK_ELIDED, 0);
    HB_set_slots(&f, targ, tslots, 2, NULL);
    targs[0] = targ;

    memset(&sig, 0, sizeof sig);
    memset(&sig0, 0, sizeof sig0);
    memset(&cal, 0, sizeof cal);
    names[0] = HB_sym(&f, "a");
    names[1] = HB_sym(&f, "b");
    sig.life_name = names;
    sig.nlife = 2;
    bd[0].longer = 1;
    bd[0].shorter = 0;
    sig.bound = bd;
    sig.nbound = 1;
    im[0].longer = 1;
    im[0].shorter = 0;
    sig.implied = im;
    sig.nimplied = 1;
    p0[0].kind = SG_LIFE;
    p0[0].idx = 0;
    p1[0].kind = SG_TPARAM;
    p1[0].idx = 0;
    pslots[0].n = 1;
    pslots[0].s = p0;
    pslots[1].n = 1;
    pslots[1].s = p1;
    sig.param = NULL;
    sig.pslots = pslots;
    sig.nparam = 2;
    rs[0].kind = SG_TPARAM;
    rs[0].idx = 0;
    rs[1].kind = SG_LIFE;
    rs[1].idx = 1;
    rs[2].kind = SG_STATIC;
    rs[2].idx = 0;
    sig.rslots.n = 3;
    sig.rslots.s = rs;

    cal = HB_callee_fn(77, &sig0);
    cal.sig = &sig;
    cal.targs = targs;
    cal.ntargs = 1;

    CHECK(sig_instantiate(&cx, &rcx, &cal, &ci1));
    CHECK_EQ_INT(ci1.var0, 0);
    CHECK_EQ_INT(ci1.nvars, 4);
    CHECK_EQ_INT(rcx.nvars, 4);
    CHECK(rcx.val != NULL);
    CHECK_EQ_INT(ci1.nlife, 2);
    CHECK_EQ_INT(ci1.life[0], 0);
    CHECK_EQ_INT(ci1.life[1], 1);
    CHECK_EQ_INT(ci1.ntarg, 1);
    CHECK_EQ_INT(ci1.targ_nslots[0], 2);
    CHECK_EQ_INT(ci1.targ_var[0], 2);
    CHECK_EQ_INT(ci1.targ_var[1], 3);
    CHECK_EQ_INT(ci1.nparam, 2);
    CHECK_EQ_INT(ci1.param_nslots[0], 1);
    CHECK_EQ_INT(ci1.param_var[0], 0);
    CHECK_EQ_INT(ci1.param_nslots[1], 2);
    CHECK_EQ_INT(ci1.param_var[1], 2);
    CHECK_EQ_INT(ci1.param_var[2], 3);
    CHECK_EQ_INT(ci1.nret_slots, 4);
    CHECK_EQ_INT(ci1.ret_var[0], 2);
    CHECK_EQ_INT(ci1.ret_var[1], 3);
    CHECK_EQ_INT(ci1.ret_var[2], 1);
    CHECK_EQ_INT(ci1.ret_var[3], 0);
    CHECK_EQ_INT(ci1.nbound, 1);
    CHECK_EQ_INT(ci1.bound_longer[0], 1);
    CHECK_EQ_INT(ci1.bound_shorter[0], 0);
    CHECK_EQ_INT(ci1.nimplied, 1);
    CHECK_EQ_INT(ci1.implied_longer[0], 1);
    CHECK_EQ_INT(ci1.implied_shorter[0], 0);

    CHECK(sig_instantiate(&cx, &rcx, &cal, &ci2));
    CHECK_EQ_INT(ci2.var0, 4);
    CHECK_EQ_INT(ci2.nvars, 4);
    CHECK_EQ_INT(rcx.nvars, 8);
    CHECK_EQ_INT(ci2.life[0], 4);
    CHECK_EQ_INT(ci2.life[1], 5);
    CHECK_EQ_INT(ci2.targ_var[0], 6);
    CHECK_EQ_INT(ci2.targ_var[1], 7);
    CHECK(!bits_test(&rcx.val[0], 0));
    CHECK_EQ_INT(ci1.life[0], 0);

    /* A signature with no lifetimes and no slots allocates no variables. */
    {
        SirSig empty;
        CallInst ci3;

        memset(&empty, 0, sizeof empty);
        cal.sig = &empty;
        cal.targs = NULL;
        cal.ntargs = 0;
        CHECK(sig_instantiate(&cx, &rcx, &cal, &ci3));
        CHECK_EQ_INT(ci3.nvars, 0);
        CHECK_EQ_INT(ci3.var0, 8);
        CHECK_EQ_INT(rcx.nvars, 8);
    }
    HB_free(&f);
}

void test_regions_alloc_and_univ(void) {
    Hb f;
    CheckCx cx;
    RegionCx rcx;
    SirBody *b;
    SirSig *sig;
    SirTy t_ref, t_mix, t_static;
    SirSlot s_one[1], s_two[2];
    SirLocal l0, l1, l2;
    SirBlock blk0, blk1;
    Sym names[3];
    SigBound bd[1], im[1];
    uint32_t npoints, e1, e2, e3;

    HB_init(&f);
    HB_cx(&f, &cx, NULL);
    memset(&rcx, 0, sizeof rcx);
    b = HB_body(&f, "body");

    t_ref = HB_ref(&f, f.t_i32);
    s_one[0] = slot_of((uint8_t)SRK_ELIDED, 0);
    HB_set_slots(&f, t_ref, s_one, 1, NULL);
    t_mix = HB_ref(&f, f.t_i32);
    s_two[0] = slot_of((uint8_t)SRK_PARAM, 0);
    s_two[1] = slot_of((uint8_t)SRK_ELIDED, 0);
    HB_set_slots(&f, t_mix, s_two, 2, NULL);
    t_static = HB_ref(&f, f.t_i32);
    s_one[0] = slot_of((uint8_t)SRK_STATIC, 0);
    HB_set_slots(&f, t_static, s_one, 1, NULL);

    l0 = HB_local(&f, b, t_ref, "r", LF_RET);
    l1 = HB_local(&f, b, t_mix, "x", LF_ARG);
    l2 = HB_local(&f, b, t_static, "s", LF_ARG);

    sig = (SirSig *)arena_alloc(f.a, sizeof *sig);
    memset(sig, 0, sizeof *sig);
    names[0] = HB_sym(&f, "a");
    names[1] = HB_sym(&f, "b");
    names[2] = HB_sym(&f, "c");
    sig->life_name = names;
    sig->nlife = 3;
    bd[0].longer = 1;
    bd[0].shorter = 0;
    sig->bound = bd;
    sig->nbound = 1;
    im[0].longer = 2;
    im[0].shorter = 1;
    sig->implied = im;
    sig->nimplied = 1;
    b->sig = sig;

    blk0 = HB_block(b);
    blk1 = HB_block(b);
    b->entry = blk0;
    HB_term(b, blk0, HB_goto(&f, blk1));
    HB_term(b, blk1, HB_intrin_call0(&f, IN_SCOPE_ENTER, HB_no_place(), blk0));
    HB_finish(b);
    npoints = b->npoints;
    CHECK(npoints > 0);

    rcx.body = b;
    regions_alloc(&rcx, &cx);
    CHECK_EQ_INT(rcx.nuniv, 3);
    CHECK_EQ_INT(rcx.nelem, npoints + 3);
    CHECK_EQ_INT(rcx.nvars, 1 + 3 + 4 + 1);
    CHECK_EQ_INT(rcx.local_nslots[0], 1);
    CHECK_EQ_INT(rcx.local_nslots[1], 2);
    CHECK_EQ_INT(rcx.local_nslots[2], 1);
    CHECK_EQ_INT(rcx.local_var0[0], 4);
    CHECK_EQ_INT(rcx.local_var0[1], 5);
    CHECK_EQ_INT(rcx.local_var0[2], 7);
    CHECK_EQ_INT(regions_slot_var(&rcx, l0, 0), 4);
    CHECK_EQ_INT(regions_slot_var(&rcx, l1, 0), 1);
    CHECK_EQ_INT(regions_slot_var(&rcx, l1, 1), 6);
    CHECK_EQ_INT(regions_slot_var(&rcx, l2, 0), 0);
    CHECK_EQ_INT(regions_slot_var(&rcx, l0, 1), SIR_NONE);
    CHECK_EQ_INT(regions_scope_count(&rcx), 1);
    CHECK_EQ_INT(regions_scope_var(&rcx, blk0), SIR_NONE);
    CHECK_EQ_INT(regions_scope_var(&rcx, blk1), 8);
    CHECK_EQ_INT(univ_count(sig), 3);

    e1 = npoints;
    e2 = npoints + 1;
    e3 = npoints + 2;
    CHECK_EQ_INT(univ_end_elem(&rcx, 1), e1);
    CHECK_EQ_INT(univ_end_elem(&rcx, 2), e2);
    CHECK_EQ_INT(univ_end_elem(&rcx, 3), e3);
    CHECK_EQ_INT(univ_end_elem(&rcx, 0), SIR_NONE);
    CHECK_EQ_INT(univ_end_elem(&rcx, 4), SIR_NONE);
    CHECK_EQ_INT(univ_end_var(&rcx, e2), 2);
    CHECK_EQ_INT(univ_end_var(&rcx, 0), SIR_NONE);
    CHECK_EQ_INT(univ_life_var(&rcx, 2), 3);
    CHECK_EQ_INT(univ_life_var(&rcx, 3), SIR_NONE);
    CHECK_EQ_INT(univ_name_var(&rcx, HB_sym(&f, "b")), 2);
    CHECK_EQ_INT(univ_name_var(&rcx, HB_sym(&f, "zz")), SIR_NONE);

    CHECK_EQ_INT(bits_count(&rcx.val[0]), (int)rcx.nelem);
    CHECK(bits_test(&rcx.val[0], 0));
    CHECK(bits_test(&rcx.val[0], e3));
    CHECK(bits_test(&rcx.val[1], 0));
    CHECK(bits_test(&rcx.val[1], e1));
    CHECK(!bits_test(&rcx.val[1], e2));
    CHECK(!bits_test(&rcx.val[1], e3));
    CHECK(bits_test(&rcx.val[2], e2));
    CHECK(bits_test(&rcx.val[2], e1));
    CHECK(!bits_test(&rcx.val[2], e3));
    CHECK(bits_test(&rcx.val[3], e3));
    CHECK(bits_test(&rcx.val[3], e2));
    CHECK(bits_test(&rcx.val[3], e1));

    CHECK(univ_declared_outlives(&rcx, 3, 1));
    CHECK(univ_declared_outlives(&rcx, 3, 2));
    CHECK(univ_declared_outlives(&rcx, 2, 1));
    CHECK(!univ_declared_outlives(&rcx, 1, 2));
    CHECK(univ_declared_outlives(&rcx, 0, 3));
    CHECK(!univ_declared_outlives(&rcx, 2, 0));
    CHECK(univ_justified(&rcx, 3, e1));
    CHECK(!univ_justified(&rcx, 1, e2));
    CHECK(univ_justified(&rcx, 1, 0));
    CHECK(univ_justified(&rcx, 0, e3));

    /* Named/static slot variables are seeded with their canonical value;
       an elided slot starts empty. */
    CHECK(bits_eq(&rcx.val[5], &rcx.val[1]));
    CHECK(bits_eq(&rcx.val[7], &rcx.val[0]));
    CHECK_EQ_INT(bits_count(&rcx.val[4]), 0);

    HB_free(&f);
}

void test_regions_solve(void) {
    Arena *a = arena_new();
    Bits *val;
    Outlives c[5];
    RegionCx rcx;
    uint32_t i;

    memset(&rcx, 0, sizeof rcx);
    val = (Bits *)arena_alloc(a, 4 * sizeof *val);
    for (i = 0; i < 4; i++)
        val[i] = *bits_new(a, 4);
    bits_set(&val[0], 0);
    bits_set(&val[3], 1);
    memset(c, 0, sizeof c);
    c[0].longer = 1; c[0].shorter = 0; c[0].reason = RS_ASSIGN;
    c[1].longer = 2; c[1].shorter = 1; c[1].reason = RS_CALL;
    c[2].longer = 3; c[2].shorter = 2; c[2].reason = RS_RETURN;
    c[3].longer = 2; c[3].shorter = 1; c[3].reason = RS_LIVE;    /* duplicate */
    c[4].longer = 0; c[4].shorter = 3; c[4].reason = RS_STORE;   /* cycle */
    rcx.nvars = 4;
    rcx.nelem = 4;
    rcx.val = val;
    rcx.cons.v = c;
    rcx.cons.n = 5;
    rcx.cons.cap = 5;

    CHECK_EQ_INT(regions_solve(&rcx), 0);
    CHECK_EQ_INT(rcx.cons.n, 4);
    for (i = 0; i < 4; i++) {
        CHECK(bits_test(&val[i], 0));
        CHECK(bits_test(&val[i], 1));
    }
    CHECK(!bits_test(&val[0], 2));

    bits_set(&val[0], 2);
    bits_set(&val[2], 3);
    CHECK_EQ_INT(regions_solve(&rcx), 0);
    for (i = 0; i < 4; i++) {
        CHECK(bits_test(&val[i], 2));
        CHECK(bits_test(&val[i], 3));
    }
    arena_free(a);
}

int main(void) {
    test_sig_of_cache();
    test_sig_instantiate();
    test_regions_alloc_and_univ();
    test_regions_solve();
    TEST_MAIN_END();
}
