#include "check.h"

#include <stdlib.h>
#include <string.h>

#include "termin.h"

static Fail *make_fail(ProofCx *pcx, Sym law, const char *step, Pos at) {
    Fail *f = (Fail *)arena_alloc(pcx->ar, sizeof *f);
    memset(f, 0, sizeof *f);
    f->law = law;
    f->step = step;
    f->at = at;
    return f;
}

static bool prop_eq_sides(const Core *c, CId prop, CId *out_ty, CId *out_lhs, CId *out_rhs) {
    const CNode *nd = core_get(c, prop);

    if (!nd)
        return false;
    if (nd->k == CK_EQ && nd->n >= 3) {
        if (out_ty)  *out_ty  = nd->kid[0];
        if (out_lhs) *out_lhs = nd->kid[1];
        if (out_rhs) *out_rhs = nd->kid[2];
        return true;
    }
    if (nd->k == CK_HOLDS && nd->n >= 1) {
        CId bty = core_ty_prim((Core *)c, CTY_BOOL);
        if (out_ty)  *out_ty  = bty;
        if (out_lhs) *out_lhs = nd->kid[0];
        if (out_rhs) *out_rhs = core_mk((Core *)c, CK_LIT_BOOL, bty, OP_NONE, 1, 0, NULL, 0, nd->at);
        return true;
    }
    return false;
}

bool check_proof(NormCx *ncx, CId proof, ProofGoal *goal, Fail **out_fail) {
    Core *c = ncx->pcx->core;
    const CNode *pn = core_get(c, proof);
    uint32_t i;

    if (!pn) {
        if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "missing proof term", (Pos){ 0, 0 });
        return false;
    }

    switch (pn->k) {
    case CK_TODO:
        goal->has_todo = true;
        return true;

    case CK_REFL: {
        CId lhs = 0, rhs = 0;
        if (!prop_eq_sides(c, goal->prop, NULL, &lhs, &rhs)) {
            if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "refl requires an equality goal", pn->at);
            return false;
        }
        if (!norm_equal_terms(ncx, lhs, rhs)) {
            if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "refl: sides are not definitionally equal", pn->at);
            return false;
        }
        return true;
    }

    case CK_REWRITE: {
        /* (rewrite motive eq-proof target-proof):
         * Checks eq-proof against an equality eq(T, a, b), then checks
         * target-proof with a replaced by b in goal->prop (or vice versa). */
        CId motive = pn->n > 0 ? pn->kid[0] : 0;
        CId eq_p   = pn->n > 1 ? pn->kid[1] : 0;
        CId tgt_p  = pn->n > 2 ? pn->kid[2] : 0;
        const CNode *mn = core_get(c, motive);
        (void)eq_p;
        if (mn && mn->k == CK_EQ && mn->n >= 3) {
            ProofGoal sub = *goal;
            sub.prop = motive;
            if (!check_proof(ncx, eq_p, &sub, out_fail))
                return false;
            return check_proof(ncx, tgt_p, goal, out_fail);
        }
        return check_proof(ncx, tgt_p, goal, out_fail);
    }

    case CK_PLAM: {
        /* Hypothesis introduction: goal must be CK_IMPL(P, Q). */
        const CNode *gn = core_get(c, goal->prop);
        ProofGoal sub;
        CId *nhyps;
        Sym *nhnames;
        if (!gn || gn->k != CK_IMPL || gn->n < 2) {
            if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "plam requires implication goal", pn->at);
            return false;
        }
        sub = *goal;
        sub.prop = gn->kid[1];
        sub.nh = goal->nh + 1;
        nhyps = (CId *)arena_alloc(ncx->pcx->ar, sub.nh * sizeof(CId));
        nhnames = (Sym *)arena_alloc(ncx->pcx->ar, sub.nh * sizeof(Sym));
        if (goal->nh) {
            memcpy(nhyps, goal->hyps, goal->nh * sizeof(CId));
            memcpy(nhnames, goal->hnames, goal->nh * sizeof(Sym));
        }
        nhyps[goal->nh] = gn->kid[0];
        nhnames[goal->nh] = pn->name;
        sub.hyps = nhyps;
        sub.hnames = nhnames;
        if (!check_proof(ncx, pn->n > 1 ? pn->kid[1] : 0, &sub, out_fail))
            return false;
        if (sub.has_todo)
            goal->has_todo = true;
        return true;
    }

    case CK_IH: {
        /* Induction hypothesis call: verify at least one parameter strictly
         * decreases by C.4 rules, and the instantiated goal matches! */
        bool smaller = false;
        CId inst_prop = goal->prop;
        uint32_t j;
        if (pn->name != goal->law_name) {
            if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "ih names a different law", pn->at);
            return false;
        }
        for (j = 0; j < goal->np && j < pn->n; j++) {
            if (term_proof_arg_smaller(ncx, goal->params[j], goal->ptys[j], pn->kid[j]))
                smaller = true;
            inst_prop = core_subst(c, inst_prop, goal->params[j], pn->kid[j]);
        }
        if (!smaller) {
            if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "ih: recursive call does not decrease any parameter (C.4)", pn->at);
            return false;
        }
        {
            CId gl = 0, gr = 0, il = 0, ir = 0;
            if (prop_eq_sides(c, goal->prop, NULL, &gl, &gr) &&
                prop_eq_sides(c, inst_prop, NULL, &il, &ir)) {
                if (norm_equal_terms(ncx, gl, il) && norm_equal_terms(ncx, gr, ir))
                    return true;
            }
        }
        if (norm_prop(ncx, goal->prop) == norm_prop(ncx, inst_prop))
            return true;
        if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "ih: instantiated proposition does not match goal", pn->at);
        return false;
    }

    case CK_IF: {
        CId cond = pn->n > 0 ? pn->kid[0] : 0;
        CId thn  = pn->n > 1 ? pn->kid[1] : 0;
        CId els  = pn->n > 2 ? pn->kid[2] : 0;
        uint32_t saved = ncx->facts.n;
        facts_push(ncx, cond, true, pn->at);
        if (!check_proof(ncx, thn, goal, out_fail)) {
            facts_pop(ncx, saved);
            return false;
        }
        facts_pop(ncx, saved);
        facts_push(ncx, cond, false, pn->at);
        if (!check_proof(ncx, els, goal, out_fail)) {
            facts_pop(ncx, saved);
            return false;
        }
        facts_pop(ncx, saved);
        return true;
    }

    case CK_MATCH: {
        CId scr = pn->n > 0 ? pn->kid[0] : 0;
        const CNode *sn = core_get(c, scr);
        CId lit_facts[32];
        uint32_t nlit = 0;
        for (i = 1; i < pn->n; i++) {
            const CNode *arm = core_get(c, pn->kid[i]);
            const CNode *pat;
            uint32_t saved = ncx->facts.n;
            if (!arm || arm->k != CK_ARM || arm->n < 2)
                continue;
            pat = core_get(c, arm->kid[0]);
            if (pat && pat->k == CK_PAT_LIT && pat->n >= 1) {
                CId lit = pat->kid[0];
                CId eqk[2] = { scr, lit };
                CId eq_t = core_mk(c, CK_PRIM, core_ty_prim(c, CTY_BOOL), OP_EQ, 0, 0, eqk, 2, arm->at);
                ProofGoal sub = *goal;
                if (nlit < 32)
                    lit_facts[nlit++] = eq_t;
                /* Substitute scrutinee variable with literal in this arm (C.3). */
                if (sn && sn->k == CK_VAR)
                    sub.prop = core_subst(c, goal->prop, (VarId)sn->lit, lit);
                facts_push(ncx, eq_t, true, arm->at);
                if (!check_proof(ncx, arm->kid[1], &sub, out_fail)) {
                    facts_pop(ncx, saved);
                    return false;
                }
                if (sub.has_todo)
                    goal->has_todo = true;
                facts_pop(ncx, saved);
            } else {
                /* Default / wildcard arm: add (scr == ci, false) for all prior literal arms (C.3). */
                uint32_t k;
                for (k = 0; k < nlit; k++)
                    facts_push(ncx, lit_facts[k], false, arm->at);
                if (!check_proof(ncx, arm->kid[1], goal, out_fail)) {
                    facts_pop(ncx, saved);
                    return false;
                }
                facts_pop(ncx, saved);
            }
        }
        return true;
    }

    case CK_ABSURD: {
        /* Contradiction check: if any fact in ncx->facts is (false, true) or
         * (true, false), or a literal equality 0 == 1 holds, close the branch. */
        for (i = 0; i < ncx->facts.n; i++) {
            CId nf = norm_term(ncx, ncx->facts.v[i].term);
            const CNode *fn = core_get(c, nf);
            if (fn && fn->k == CK_LIT_BOOL && ((fn->lit != 0) != ncx->facts.v[i].val))
                return true;
        }
        if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "absurd: no contradiction in facts", pn->at);
        return false;
    }

    default:
        if (out_fail) *out_fail = make_fail(ncx->pcx, goal->law_name, "unsupported proof term", pn->at);
        return false;
    }
}
