#include "arena.h"
#include "intern.h"
#include "proof/check.h"
#include "proof/core.h"
#include "proof/facts_judge.h"
#include "proof/from_hir.h"
#include "proof/modes.h"
#include "proof/norm.h"
#include "proof/proof.h"
#include "proof/ssa_mut.h"
#include "proof/termin.h"
#include "syntax/ast.h"
#include "harness.h"

#include <string.h>

static Pos np(void) {
    Pos p = { 0, 0 };
    return p;
}

/* Proposal #12: --require=proved vs --require=proved-strict with prelude axioms */
static void test_p12_prelude_axioms_gate(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);

    /* Obl 0: proved using only prelude axiom -> GL_PROVED (passes proved, fails proved-strict) */
    {
        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "add_zero_u64", 12);
        o->mode = MD_PROOF;
        o->st = ST_PROVED_PRELUDE;
        assume_add(a, &o->deps, (Assume){ AS_PRELUDE, intern(in, "u64_add_zero", 12), ST_AXIOM, "C99" });
        o->level = obl_level(o);
        CHECK(o->level == GL_PROVED);

        ProofResult res;
        memset(&res, 0, sizeof res);
        res.obls = o;
        res.nobls = 1;
        CHECK(gate_exit(&res, GL_PROVED) == 0);
        CHECK(gate_exit(&res, GL_PROVED_STRICT) == 1);
    }

    /* Obl 1: pure proved (empty assumptions) -> GL_PROVED_STRICT */
    {
        Obl *o = proof_cx_add_obl(&pcx);
        o->name = intern(in, "pure_refl", 9);
        o->mode = MD_PROOF;
        o->st = ST_PROVED;
        o->level = obl_level(o);
        CHECK(o->level == GL_PROVED_STRICT);

        ProofResult res;
        memset(&res, 0, sizeof res);
        res.obls = o;
        res.nobls = 1;
        CHECK(gate_exit(&res, GL_PROVED) == 0);
        CHECK(gate_exit(&res, GL_PROVED_STRICT) == 0);
    }

    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

/* Proposal #14: All 5 general C.3a monotonicity rules for decreases(m) */
static void test_p14_decreases_five_rules(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    Core *c = core_new(a, in);
    CId tu64 = core_ty_int(c, 64, false);
    CId tbool = core_ty_prim(c, CTY_BOOL);

    CId c0 = core_mk(c, CK_LIT_INT, tu64, OP_NONE, 0, 0, NULL, 0, np());
    CId c1 = core_mk(c, CK_LIT_INT, tu64, OP_NONE, 1, 0, NULL, 0, np());
    CId c2 = core_mk(c, CK_LIT_INT, tu64, OP_NONE, 2, 0, NULL, 0, np());

    CId va = core_mk(c, CK_VAR, tu64, OP_NONE, 1, intern(in, "a", 1), NULL, 0, np());
    CId vb = core_mk(c, CK_VAR, tu64, OP_NONE, 2, intern(in, "b", 1), NULL, 0, np());
    CId vi = core_mk(c, CK_VAR, tu64, OP_NONE, 3, intern(in, "i", 1), NULL, 0, np());
    CId vn = core_mk(c, CK_VAR, tu64, OP_NONE, 4, intern(in, "n", 1), NULL, 0, np());
    CId vlo = core_mk(c, CK_VAR, tu64, OP_NONE, 5, intern(in, "lo", 2), NULL, 0, np());
    CId vmid = core_mk(c, CK_VAR, tu64, OP_NONE, 6, intern(in, "mid", 3), NULL, 0, np());
    CId vhi = core_mk(c, CK_VAR, tu64, OP_NONE, 7, intern(in, "hi", 2), NULL, 0, np());

    /* Rule 1: a > 0 => (a - 2) < a */
    {
        CId k1[2] = { va, c0 }; CId a_gt_0 = core_mk(c, CK_PRIM, tbool, OP_GT, 0, 0, k1, 2, np());
        CId k2[2] = { va, c2 }; CId am2 = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k2, 2, np());
        CId k3[2] = { am2, va }; CId goal = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k3, 2, np());
        CFact G[1] = { { a_gt_0, true, 0, NULL, 0, 0 } };
        Deriv *d = facts_judge(a, c, G, 1, goal, true);
        CHECK(d != NULL && d->r == DR_MONO_SUB);
    }

    /* Rule 2: i < n => (n - (i + 2)) < (n - i) */
    {
        CId k1[2] = { vi, vn }; CId i_lt_n = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k1, 2, np());
        CId k2[2] = { vi, c2 }; CId ip2 = core_mk(c, CK_PRIM, tu64, OP_ADD, 0, 0, k2, 2, np());
        CId k3[2] = { vn, ip2 }; CId m1 = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k3, 2, np());
        CId k4[2] = { vn, vi }; CId m0 = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k4, 2, np());
        CId k5[2] = { m1, m0 }; CId goal = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k5, 2, np());
        CFact G[1] = { { i_lt_n, true, 0, NULL, 0, 0 } };
        Deriv *d = facts_judge(a, c, G, 1, goal, true);
        CHECK(d != NULL && d->r == DR_MONO_ADD);
    }

    /* Rule 3 (Binary search BOTH branches): lo <= mid && mid < hi =>
     *   (mid - lo) < (hi - lo)  AND  (hi - (mid + 1)) < (hi - lo) */
    {
        CId k_le[2] = { vlo, vmid }; CId f_le = core_mk(c, CK_PRIM, tbool, OP_LE, 0, 0, k_le, 2, np());
        CId k_lt[2] = { vmid, vhi }; CId f_lt = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k_lt, 2, np());
        CFact G[2] = { { f_le, true, 0, NULL, 0, 0 }, { f_lt, true, 0, NULL, 0, 0 } };

        CId k_m0[2] = { vhi, vlo }; CId m0 = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k_m0, 2, np());
        CId k_m1a[2] = { vmid, vlo }; CId m1a = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k_m1a, 2, np());
        CId k_ga[2] = { m1a, m0 }; CId ga = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k_ga, 2, np());
        Deriv *da = facts_judge(a, c, G, 2, ga, true);
        CHECK(da != NULL && da->r == DR_MONO_INTERVAL);

        CId k_mp1[2] = { vmid, c1 }; CId mp1 = core_mk(c, CK_PRIM, tu64, OP_ADD, 0, 0, k_mp1, 2, np());
        CId k_m1b[2] = { vhi, mp1 }; CId m1b = core_mk(c, CK_PRIM, tu64, OP_SUB, 0, 0, k_m1b, 2, np());
        CId k_gb[2] = { m1b, m0 }; CId gb = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, k_gb, 2, np());
        Deriv *db = facts_judge(a, c, G, 2, gb, true);
        CHECK(db != NULL && db->r == DR_MONO_INTERVAL);
    }

    /* Rule 4: a > 0 => (a / 2) < a and (a >> 1) < a */
    {
        CId k1[2] = { va, c0 }; CId a_gt_0 = core_mk(c, CK_PRIM, tbool, OP_GT, 0, 0, k1, 2, np());
        CFact G[1] = { { a_gt_0, true, 0, NULL, 0, 0 } };
        CId kd[2] = { va, c2 }; CId ad2 = core_mk(c, CK_PRIM, tu64, OP_DIV, 0, 0, kd, 2, np());
        CId kg1[2] = { ad2, va }; CId g1 = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, kg1, 2, np());
        CHECK(facts_judge(a, c, G, 1, g1, true) != NULL);

        CId ks[2] = { va, c1 }; CId as1 = core_mk(c, CK_PRIM, tu64, OP_SHR, 0, 0, ks, 2, np());
        CId kg2[2] = { as1, va }; CId g2 = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, kg2, 2, np());
        CHECK(facts_judge(a, c, G, 1, g2, true) != NULL);
    }

    /* Rule 5 (Euclid's GCD): b > 0 => (a % b) < b */
    {
        CId k1[2] = { vb, c0 }; CId b_gt_0 = core_mk(c, CK_PRIM, tbool, OP_GT, 0, 0, k1, 2, np());
        CFact G[1] = { { b_gt_0, true, 0, NULL, 0, 0 } };
        CId kr[2] = { va, vb }; CId rem = core_mk(c, CK_PRIM, tu64, OP_REM, 0, 0, kr, 2, np());
        CId kg[2] = { rem, vb }; CId g = core_mk(c, CK_PRIM, tbool, OP_LT, 0, 0, kg, 2, np());
        Deriv *d = facts_judge(a, c, G, 1, g, true);
        CHECK(d != NULL && d->r == DR_MONO_MOD);
    }

    core_free(c);
    intern_free(in);
    arena_free(a);
}

/* Proposal #15: SSA state-passing `by proof` for pure `mut` function inc_in_place */
static void test_p15_ssa_mut_proof(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);

    /* fn inc_in_place(x: ^u32) -> void { x = x + 1; } */
    CId tu32 = core_ty_int(pcx.core, 32, false);
    Sym s_inc = intern(in, "inc_in_place", 12);
    Sym s_x = intern(in, "x", 1);
    CId vx = core_mk(pcx.core, CK_VAR, tu32, OP_NONE, 1, s_x, NULL, 0, np());
    CId c1 = core_mk(pcx.core, CK_LIT_INT, tu32, OP_NONE, 1, 0, NULL, 0, np());
    CId ak[2] = { vx, c1 };
    CId xp1 = core_mk(pcx.core, CK_PRIM, tu32, OP_ADD, 0, 0, ak, 2, np());
    CId asgn_k[2] = { vx, xp1 };
    CId asgn = core_mk(pcx.core, CK_ASSIGN, 0, OP_NONE, 0, 0, asgn_k, 2, np());
    CId body = core_mk(pcx.core, CK_BLOCK, 0, OP_NONE, 0, 0, &asgn, 1, np());

    CFn fn;
    memset(&fn, 0, sizeof fn);
    fn.name = s_inc;
    fn.np = 1;
    fn.params = (VarId *)arena_alloc(a, sizeof(VarId)); fn.params[0] = 1;
    fn.pnames = (Sym *)arena_alloc(a, sizeof(Sym));     fn.pnames[0] = s_x;
    fn.ptys   = (CId *)arena_alloc(a, sizeof(CId));     fn.ptys[0] = tu32;
    fn.pmode  = (uint8_t *)arena_alloc(a, sizeof(uint8_t)); fn.pmode[0] = PM_MUT;
    fn.ret    = core_ty_prim(pcx.core, CTY_UNIT);
    fn.body   = body;

    CFn *pure_fn = ssa_lower_mut_fn(&pcx, &fn);
    CHECK(pure_fn != NULL && !fn_has_mut_params(pure_fn));
    proof_cx_add_fn(&pcx, pure_fn);

    /* Prove: inc_in_place(x).1 == x + 1 by refl()! */
    CId call = core_mk(pcx.core, CK_CALL, pure_fn->ret, OP_NONE, 0, s_inc, &vx, 1, np());
    CId out_x = core_mk(pcx.core, CK_FIELD, tu32, OP_NONE, 1, 0, &call, 1, np());
    CId ek[3] = { tu32, out_x, xp1 };
    CId prop = core_mk(pcx.core, CK_EQ, core_ty_prim(pcx.core, CTY_PROP), OP_NONE, 0, 0, ek, 3, np());
    CId refl = core_mk(pcx.core, CK_REFL, 0, OP_NONE, 0, 0, NULL, 0, np());

    Obl *o = proof_cx_add_obl(&pcx);
    o->name = intern(in, "inc_in_place.ensures", 20);
    o->mode = MD_PROOF;
    o->prop = prop;
    o->proof = refl;
    mode_run_proof(&pcx, o);
    CHECK(o->st == ST_PROVED);

    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

/* M7-003: HS_WHILE extracts decreases(e) from s->ast->e into CK_WHILE kid[1] */
static void test_m7_003_while_decreases(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    ProofOpts opts;
    ProofTarget tgt = { 64, 64, 16, 32, 64, 64, 64 };
    ProofCx pcx;
    TrEnv env;
    NormCx ncx;
    Sym sn = intern(in, "n", 1);
    Node dec_ast, while_ast;
    HirStmt hs;
    HirBlock body;
    CId tu64, loop_id;
    const CNode *nd;
    const char *why = NULL;

    proof_opts_default(&opts);
    proof_cx_init(&pcx, a, in, NULL, &opts, tgt);
    tu64 = core_ty_int(pcx.core, 64, false);
    tr_env_init(&env, intern(in, "f", 1));
    tr_env_push(&env, NULL, sn, 42, tu64);

    memset(&dec_ast, 0, sizeof dec_ast);
    dec_ast.kind = NK_IDENT;
    dec_ast.name = sn;

    memset(&while_ast, 0, sizeof while_ast);
    while_ast.kind = NK_WHILE;
    while_ast.e = &dec_ast;

    memset(&body, 0, sizeof body);
    memset(&hs, 0, sizeof hs);
    hs.kind = HS_WHILE;
    hs.ast = &while_ast;
    hs.then = &body;

    loop_id = tr_stmt(&pcx, &hs, FM_PROOF, &env);
    nd = core_get(pcx.core, loop_id);
    CHECK(nd != NULL && nd->k == CK_WHILE && nd->n == 3);
    CHECK(nd->kid[1] != 0);
    {
        const CNode *dec = core_get(pcx.core, nd->kid[1]);
        CHECK(dec != NULL && dec->k == CK_VAR && dec->name == sn && dec->lit == 42);
    }

    memset(&ncx, 0, sizeof ncx);
    ncx.pcx = &pcx;
    CHECK(term_loop_ok(&ncx, loop_id, &why));
    CHECK(why == NULL);

    /* Without decreases, term_loop_ok rejects the loop. */
    while_ast.e = NULL;
    loop_id = tr_stmt(&pcx, &hs, FM_PROOF, &env);
    CHECK(!term_loop_ok(&ncx, loop_id, &why));
    CHECK(why != NULL);

    tr_env_free(&env);
    proof_cx_free(&pcx);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_p12_prelude_axioms_gate();
    test_p14_decreases_five_rules();
    test_p15_ssa_mut_proof();
    test_m7_003_while_decreases();
    return sc_fails != 0;
}
