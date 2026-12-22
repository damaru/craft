#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "proof/core.h"
#include "proof/eval.h"
#include "proof/modes.h"
#include "proof/proof.h"
#include "proof/testgen.h"
#include "harness.h"

#include <string.h>

static Pos np(void) {
    Pos p = { 0, 0 };
    return p;
}

static void test_splitmix_and_fnv(void) {
    Rng r1 = rng_for_obl(PROOF_DEFAULT_SEED, "foo.craft::add_comm");
    Rng r2 = rng_for_obl(PROOF_DEFAULT_SEED, "foo.craft::add_comm");
    Rng r3 = rng_for_obl(PROOF_DEFAULT_SEED, "foo.craft::mul_comm");
    CHECK(rng_next(&r1) == rng_next(&r2));
    CHECK(rng_next(&r1) != rng_next(&r3));
}

static void test_by_test_all_and_counterex(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);

    /* Law 1: forall x: u8, x + 0 == x (by test(all())) -> PASSES all 256 values */
    {
        CId tu8 = core_ty_int(pcx.core, 8, false);
        Sym sx = intern(in, "x", 1);
        CId vx = core_mk(pcx.core, CK_VAR, tu8, OP_NONE, 1, sx, NULL, 0, np());
        CId z = core_mk(pcx.core, CK_LIT_INT, tu8, OP_NONE, 0, 0, NULL, 0, np());
        CId ak[2] = { vx, z };
        CId lhs = core_mk(pcx.core, CK_PRIM, tu8, OP_ADD, 0, 0, ak, 2, np());
        CId ek[3] = { tu8, lhs, vx };
        CId prop = core_mk(pcx.core, CK_EQ, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, ek, 3, np());

        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "add_zero_u8", 11);
        o->qname = "t.craft::add_zero_u8";
        o->mode = MD_TEST;
        o->domain = "all()";
        o->np = 1;
        o->params = (VarId *)arena_alloc(a, sizeof(VarId)); o->params[0] = 1;
        o->pnames = (Sym *)arena_alloc(a, sizeof(Sym));     o->pnames[0] = sx;
        o->ptys   = (CId *)arena_alloc(a, sizeof(CId));     o->ptys[0] = tu8;
        o->prop = prop;

        mode_run_test(&pcx, o);
        CHECK(o->st == ST_TESTED);
        CHECK(obl_level(o) == GL_TESTED);
    }

    /* Law 2: forall x: u8, x + 1 > x (by test(sample(64))) -> FAILS on boundary x = 255! */
    {
        CId tu8 = core_ty_int(pcx.core, 8, false);
        Sym sx = intern(in, "x", 1);
        CId vx = core_mk(pcx.core, CK_VAR, tu8, OP_NONE, 2, sx, NULL, 0, np());
        CId one = core_mk(pcx.core, CK_LIT_INT, tu8, OP_NONE, 1, 0, NULL, 0, np());
        CId ak[2] = { vx, one };
        CId xp1 = core_mk(pcx.core, CK_PRIM, tu8, OP_ADD, 0, 0, ak, 2, np());
        CId gk[2] = { xp1, vx };
        CId gt = core_mk(pcx.core, CK_PRIM, core_ty_prim(pcx.core, CTY_BOOL), OP_GT, 0, 0, gk, 2, np());
        CId prop = core_mk(pcx.core, CK_HOLDS, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, &gt, 1, np());

        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "inc_gt_u8", 9);
        o->qname = "t.craft::inc_gt_u8";
        o->mode = MD_TEST;
        o->domain = "sample(64)";
        o->np = 1;
        o->params = (VarId *)arena_alloc(a, sizeof(VarId)); o->params[0] = 2;
        o->pnames = (Sym *)arena_alloc(a, sizeof(Sym));     o->pnames[0] = sx;
        o->ptys   = (CId *)arena_alloc(a, sizeof(CId));     o->ptys[0] = tu8;
        o->prop = prop;

        mode_run_test(&pcx, o);
        CHECK(o->st == ST_FAILED);
        CHECK(o->fail != NULL);
        CHECK(o->fail->input_index == 3); /* boundary values: 0, 1, 254, 255 -> index 3! */
        CHECK(o->fail->counterex != NULL && strstr(o->fail->counterex, "255") != NULL);
    }

    /* Gate check: fails on ST_FAILED */
    {
        ProofResult res;
        memset(&res, 0, sizeof res);
        res.obls = pcx.obls;
        res.nobls = pcx.nobls;
        CHECK(gate_exit(&res, GL_TESTED) == 1);
        res.nobls = 1; /* only law 1 (ST_TESTED) */
        CHECK(gate_exit(&res, GL_TESTED) == 0);
        CHECK(gate_exit(&res, GL_PROVED) == 1);
    }

    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_splitmix_and_fnv();
    test_by_test_all_and_counterex();
    return sc_fails != 0;
}
