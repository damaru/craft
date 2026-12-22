#include "arena.h"
#include "diag.h"
#include "hash.h"
#include "intern.h"
#include "proof/core.h"
#include "proof/corefile.h"
#include "proof/mode_check.h"
#include "proof/modes.h"
#include "proof/proof.h"
#include "harness.h"

#include <stdio.h>
#include <string.h>

static Pos np(void) {
    Pos p = { 0, 0 };
    return p;
}

static CheckVerdict tactic_pass(ProofCx *pcx, const CheckGoal *g, void *ud) {
    (void)pcx; (void)g; (void)ud;
    return (CheckVerdict){ CV_PASS, 0, NULL };
}

static CheckVerdict tactic_synth_refl(ProofCx *pcx, const CheckGoal *g, void *ud) {
    (void)ud;
    /* Inspect elaborated target proposition and synthesize a refl() proof! */
    CId refl = core_mk(pcx->core, CK_REFL, 0, OP_NONE, 0, 0, &g->target, 1, np());
    return (CheckVerdict){ CV_PROOF, refl, NULL };
}

static CheckVerdict tactic_fail(ProofCx *pcx, const CheckGoal *g, void *ud) {
    (void)pcx; (void)g; (void)ud;
    return (CheckVerdict){ CV_FAIL, 0, "tactic rejected goal" };
}

static void test_mode_check_verdicts(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);
    proof_clear_checkers();
    proof_register_checker("t_pass", tactic_pass, NULL);
    proof_register_checker("t_refl", tactic_synth_refl, NULL);
    proof_register_checker("t_fail", tactic_fail, NULL);

    /* 1. CV_PASS -> ST_CHECKED_BY */
    {
        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "l_pass", 6);
        o->mode = MD_CHECK;
        o->reason = "t_pass";
        mode_run_check(&pcx, o);
        CHECK(o->st == ST_CHECKED_BY);
        CHECK(o->level == GL_TESTED);
    }

    /* 2. CV_PROOF -> synthesized refl() verified by Part C -> ST_PROVED (GL_PROVED_STRICT) */
    {
        CId tu32 = core_ty_int(pcx.core, 32, false);
        CId c7 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 7, 0, NULL, 0, np());
        CId c3 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 3, 0, NULL, 0, np());
        CId c10 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 10, 0, NULL, 0, np());
        CId ak[2] = { c7, c3 };
        CId sum = core_mk(pcx.core, CK_PRIM, tu32, OP_ADD, 0, 0, ak, 2, np());
        CId ek[3] = { tu32, sum, c10 };
        CId prop = core_mk(pcx.core, CK_EQ, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, ek, 3, np());

        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "l_synth", 7);
        o->mode = MD_CHECK;
        o->reason = "t_refl";
        o->prop = prop;
        mode_run_check(&pcx, o);
        CHECK(o->st == ST_PROVED);
        CHECK(o->level == GL_PROVED_STRICT);
        CHECK(o->proof != 0);
    }

    /* 3. CV_FAIL -> ST_FAILED */
    {
        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "l_fail", 6);
        o->mode = MD_CHECK;
        o->reason = "t_fail";
        mode_run_check(&pcx, o);
        CHECK(o->st == ST_FAILED);
        CHECK(o->fail != NULL);
    }

    proof_clear_checkers();
    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

static void test_corefile_and_judge_roundtrip(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;
    ProofResult res;
    const char *tmp_core = "/tmp/craft_m7_judge_rt.core";

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);

    /* Create a valid law: 2 + 2 == 4 by refl */
    {
        CId tu32 = core_ty_int(pcx.core, 32, false);
        CId c2 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 2, 0, NULL, 0, np());
        CId c4 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 4, 0, NULL, 0, np());
        CId ak[2] = { c2, c2 };
        CId sum = core_mk(pcx.core, CK_PRIM, tu32, OP_ADD, 0, 0, ak, 2, np());
        CId ek[3] = { tu32, sum, c4 };
        CId prop = core_mk(pcx.core, CK_EQ, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, ek, 3, np());
        CId refl = core_mk(pcx.core, CK_REFL, 0, OP_NONE, 0, 0, &prop, 1, np());

        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "two_plus_two", 12);
        o->mode = MD_PROOF;
        o->prop = prop;
        o->proof = refl;
        mode_run_proof(&pcx, o);
        CHECK(o->st == ST_PROVED);
        CHECK(o->main_only == 1);
    }

    memset(&res, 0, sizeof res);
    res.obls = pcx.obls;
    res.nobls = pcx.nobls;
    res.tgt = tgt;
    res.seed = PROOF_DEFAULT_SEED;
    res.max_len = PROOF_DEFAULT_MAX_LEN;
    /* Compute real SHA-256 of prelude/laws.craft so --prelude check passes! */
    {
        FILE *pf = fopen("prelude/laws.craft", "rb");
        CHECK(pf != NULL);
        if (pf) {
            Sha256 sh;
            uint8_t buf[4096];
            size_t n;
            uint8_t digest[32];
            sha256_init(&sh);
            while ((n = fread(buf, 1, sizeof buf, pf)) > 0)
                sha256_update(&sh, buf, n);
            fclose(pf);
            sha256_final(&sh, digest);
            sha256_hex(digest, res.prelude_sha256);
        }
    }

    CHECK(core_file_write(&pcx, &res, tmp_core) == 0);
    /* Run real build/judge with --prelude prelude/laws.craft -> must pass and clear main_only! */
    CHECK(judge_run(&pcx, "build/judge", tmp_core, "prelude/laws.craft", &res) == 0);
    CHECK(res.obls[0].main_only == 0);

    /* Corrupt prelude sha256 -> judge must reject! */
    res.prelude_sha256[0] = (res.prelude_sha256[0] == 'a') ? 'b' : 'a';
    CHECK(core_file_write(&pcx, &res, tmp_core) == 0);
    CHECK(judge_run(&pcx, "build/judge", tmp_core, "prelude/laws.craft", &res) != 0);

    remove(tmp_core);
    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_mode_check_verdicts();
    test_corefile_and_judge_roundtrip();
    return sc_fails != 0;
}
