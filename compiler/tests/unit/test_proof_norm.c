#include "arena.h"
#include "intern.h"
#include "proof/check.h"
#include "proof/core.h"
#include "proof/modes.h"
#include "proof/norm.h"
#include "proof/termin.h"
#include "harness.h"

#include <string.h>

static Pos np(void) {
    Pos p = { 0, 0 };
    return p;
}

static void test_norm_closed_vs_neutral(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;
    NormCx ncx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);
    norm_cx_init(&ncx, &pcx, NULL, 0, NULL);

    /* Closed u8 wrap-around: 255 + 1 == 0 */
    {
        CId tu8 = core_ty_int(pcx.core, 8, false);
        CId c255 = core_mk(pcx.core, CK_LIT_INT, tu8, OP_NONE, 255, 0, NULL, 0, np());
        CId c1   = core_mk(pcx.core, CK_LIT_INT, tu8, OP_NONE, 1,   0, NULL, 0, np());
        CId c0   = core_mk(pcx.core, CK_LIT_INT, tu8, OP_NONE, 0,   0, NULL, 0, np());
        CId ak[2] = { c255, c1 };
        CId sum = core_mk(pcx.core, CK_PRIM, tu8, OP_ADD, 0, 0, ak, 2, np());
        CHECK(norm_equal_terms(&ncx, sum, c0));
    }

    /* Neutral stays neutral (rules.md B.9 / C.3): x + 0 != x by refl! */
    {
        CId tu32 = core_ty_int(pcx.core, 32, false);
        Sym sx = intern(in, "x", 1);
        CId vx = core_mk(pcx.core, CK_VAR, tu32, OP_NONE, 1, sx, NULL, 0, np());
        CId c0 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 0, 0, NULL, 0, np());
        CId ak[2] = { vx, c0 };
        CId xp0 = core_mk(pcx.core, CK_PRIM, tu32, OP_ADD, 0, 0, ak, 2, np());
        CHECK(!norm_equal_terms(&ncx, xp0, vx));
    }

    norm_cx_free(&ncx);
    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

static void test_count_down_zero_induction(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);

    /* fn count_down(n: u32) -> u32 { if n == 0 { return 0; } else { return count_down(n - 1); } } */
    CId tu32 = core_ty_int(pcx.core, 32, false);
    CId tbool = core_ty_prim(pcx.core, CTY_BOOL);
    Sym s_cd = intern(in, "count_down", 10);
    Sym s_law = intern(in, "count_down_zero", 15);
    Sym s_n = intern(in, "n", 1);

    CId fn_n = core_mk(pcx.core, CK_VAR, tu32, OP_NONE, 10, s_n, NULL, 0, np());
    CId c0 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 0, 0, NULL, 0, np());
    CId c1 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 1, 0, NULL, 0, np());
    CId eqk[2] = { fn_n, c0 };
    CId cond = core_mk(pcx.core, CK_PRIM, tbool, OP_EQ, 0, 0, eqk, 2, np());
    CId ret0 = core_mk(pcx.core, CK_RETURN, 0, OP_NONE, 0, 0, &c0, 1, np());
    CId subk[2] = { fn_n, c1 };
    CId nm1 = core_mk(pcx.core, CK_PRIM, tu32, OP_SUB, 0, 0, subk, 2, np());
    CId rec_call = core_mk(pcx.core, CK_CALL, tu32, OP_NONE, 0, s_cd, &nm1, 1, np());
    CId ret_rec = core_mk(pcx.core, CK_RETURN, 0, OP_NONE, 0, 0, &rec_call, 1, np());
    CId ifk[3] = { cond, ret0, ret_rec };
    CId body = core_mk(pcx.core, CK_IF, 0, OP_NONE, 0, 0, ifk, 3, np());

    CFn *fn = (CFn *)arena_alloc(a, sizeof *fn);
    memset(fn, 0, sizeof *fn);
    fn->name = s_cd;
    fn->np = 1;
    fn->params = (VarId *)arena_alloc(a, sizeof(VarId)); fn->params[0] = 10;
    fn->pnames = (Sym *)arena_alloc(a, sizeof(Sym));     fn->pnames[0] = s_n;
    fn->ptys   = (CId *)arena_alloc(a, sizeof(CId));     fn->ptys[0] = tu32;
    fn->ret = tu32;
    fn->body = body;
    proof_cx_add_fn(&pcx, fn);

    /* law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof */
    CId ln = core_mk(pcx.core, CK_VAR, tu32, OP_NONE, 20, s_n, NULL, 0, np());
    CId call_ln = core_mk(pcx.core, CK_CALL, tu32, OP_NONE, 0, s_cd, &ln, 1, np());
    CId prop_k[3] = { tu32, call_ln, c0 };
    CId prop = core_mk(pcx.core, CK_EQ, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, prop_k, 3, np());

    /* proof: match n { 0 => refl(), _ => ih count_down_zero(n - 1) } */
    CId pat0 = core_mk(pcx.core, CK_PAT_LIT, 0, OP_NONE, 0, 0, &c0, 1, np());
    CId refl = core_mk(pcx.core, CK_REFL, 0, OP_NONE, 0, 0, NULL, 0, np());
    CId arm0_k[2] = { pat0, refl };
    CId arm0 = core_mk(pcx.core, CK_ARM, 0, OP_NONE, 0, 0, arm0_k, 2, np());

    CId patw = core_mk(pcx.core, CK_PAT_WILD, 0, OP_NONE, 0, 0, NULL, 0, np());
    CId lsub_k[2] = { ln, c1 };
    CId lnm1 = core_mk(pcx.core, CK_PRIM, tu32, OP_SUB, 0, 0, lsub_k, 2, np());
    CId ih = core_mk(pcx.core, CK_IH, 0, OP_NONE, 0, s_law, &lnm1, 1, np());
    CId arm1_k[2] = { patw, ih };
    CId arm1 = core_mk(pcx.core, CK_ARM, 0, OP_NONE, 0, 0, arm1_k, 2, np());

    CId mk[3] = { ln, arm0, arm1 };
    CId proof = core_mk(pcx.core, CK_MATCH, 0, OP_NONE, 0, 0, mk, 3, np());

    Obl *o = proof_cx_add_obl(&pcx);
    o->name = s_law;
    o->qname = "cd.craft::count_down_zero";
    o->mode = MD_PROOF;
    o->np = 1;
    o->params = (VarId *)arena_alloc(a, sizeof(VarId)); o->params[0] = 20;
    o->pnames = (Sym *)arena_alloc(a, sizeof(Sym));     o->pnames[0] = s_n;
    o->ptys   = (CId *)arena_alloc(a, sizeof(CId));     o->ptys[0] = tu32;
    o->prop = prop;
    o->proof = proof;

    mode_run_proof(&pcx, o);
    CHECK(o->st == ST_PROVED);
    CHECK(o->level == GL_PROVED_STRICT);
    CHECK(o->main_only == 1);

    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_norm_closed_vs_neutral();
    test_count_down_zero_induction();
    return sc_fails != 0;
}
