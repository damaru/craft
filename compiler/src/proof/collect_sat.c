#include "modes.h"

#include <stdio.h>
#include <string.h>

#include "from_hir.h"
#include "syntax/ast.h"

static const HirDef *find_req_law(const HirDef *req, Sym name) {
    uint32_t i;

    if (!req || req->kind != DK_REQ || !name)
        return NULL;
    for (i = 0; i < req->as.req.laws.n; i++) {
        const HirDef *ld = req->as.req.laws.v[i];
        if (ld && ld->name == name)
            return ld;
    }
    return NULL;
}

static Sym make_sat_obl_sym(ProofCx *pcx, const HirDef *sat, Sym member_name, const char *fallback, uint32_t idx) {
    const char *rnm = (sat && sat->as.sat.req && sat->as.sat.req->name && pcx->in)
                    ? intern_str(pcx->in, sat->as.sat.req->name, NULL) : "sat";
    const char *mnm = (member_name && pcx->in)
                    ? intern_str(pcx->in, member_name, NULL) : fallback;
    char buf[160];

    snprintf(buf, sizeof buf, "%s::%s_%u", rnm ? rnm : "sat", mnm ? mnm : "law", idx);
    return intern(pcx->in, buf, strlen(buf));
}

void collect_sats(ProofCx *pcx, const struct HirUnit *unit) {
    uint32_t i, j, k;

    if (!pcx || !unit)
        return;

    for (i = 0; i < unit->items.n; i++) {
        const HirDef *d = unit->items.v[i];
        const Node *ast;
        uint32_t idx = 0;

        if (!d || d->kind != DK_SATISFY)
            continue;
        ast = d->ast;
        if (!ast || ast->kind != NK_SATISFY)
            continue;

        for (j = 0; j < ast->list2.n; j++) {
            const Node *m = ast->list2.v[j];
            Obl *obl;
            Sym proof_fn = 0;

            if (!m)
                continue;

            if (m->kind == NK_SAT_LAW) {
                const HirDef *rlaw = find_req_law(d->as.sat.req, m->name);
                const Node *rlaw_ast = rlaw ? rlaw->ast : NULL;
                const Node *prop_ast = m->a ? m->a : (rlaw ? rlaw->as.law.prop : NULL);
                const Node *param_src = (m->list.n > 0) ? m : rlaw_ast;
                TrEnv env;
                FromMode fm;

                obl = proof_cx_add_obl(pcx);
                obl->origin = OR_SAT_LAW;
                obl->name = make_sat_obl_sym(pcx, d, m->name, "law", idx++);
                obl->qname = proof_make_qname(pcx, unit, obl->name);
                obl->at = node_pos(m);
                obl->src = d;
                obl->mode = proof_parse_discharge(pcx, m->b, &obl->domain, &obl->reason, &proof_fn);
                obl->main_only = (obl->mode == MD_PROOF) ? 1 : 0;
                fm = (obl->mode == MD_TEST) ? FM_TEST : FM_PROOF;

                tr_env_init(&env, obl->name);
                if (param_src && param_src->list.n > 0) {
                    obl->np = param_src->list.n;
                    obl->params = (VarId *)arena_alloc(pcx->ar, obl->np * sizeof(VarId));
                    obl->pnames = (Sym *)arena_alloc(pcx->ar, obl->np * sizeof(Sym));
                    obl->ptys   = (CId *)arena_alloc(pcx->ar, obl->np * sizeof(CId));
                    for (k = 0; k < obl->np; k++) {
                        const Node *pn = param_src->list.v[k];
                        obl->params[k] = proof_cx_fresh_var(pcx);
                        obl->pnames[k] = pn ? pn->name : 0;
                        obl->ptys[k]   = proof_ast_ty(pcx, pn ? pn->a : NULL, fm, obl->name);
                        tr_env_push(&env, NULL, obl->pnames[k], obl->params[k], obl->ptys[k]);
                    }
                }
                if (prop_ast)
                    obl->prop = tr_prop_node(pcx, prop_ast, &env);
                else {
                    CId t = core_mk(pcx->core, CK_LIT_BOOL, core_ty_prim(pcx->core, CTY_BOOL),
                                    OP_NONE, 1, 0, NULL, 0, obl->at);
                    obl->prop = core_mk(pcx->core, CK_HOLDS, core_ty_prim(pcx->core, CTY_PROP),
                                        OP_NONE, 0, 0, &t, 1, obl->at);
                }
                if (obl->mode == MD_PROOF)
                    obl->proof = proof_build_proof_term(pcx, unit, proof_fn, obl->prop, obl->at);
                tr_env_free(&env);
            } else if (m->kind == NK_SAT_CONTRACT) {
                obl = proof_cx_add_obl(pcx);
                obl->origin = (m->aux == CT_REQUIRES) ? OR_SAT_REQ : OR_SAT_ENS;
                obl->name = make_sat_obl_sym(pcx, d, 0,
                                             m->aux == CT_REQUIRES ? "requires" : "ensures", idx++);
                obl->qname = proof_make_qname(pcx, unit, obl->name);
                obl->at = node_pos(m);
                obl->src = d;
                obl->mode = proof_parse_discharge(pcx, m->a, &obl->domain, &obl->reason, &proof_fn);
                obl->main_only = (obl->mode == MD_PROOF) ? 1 : 0;
                {
                    CId t = core_mk(pcx->core, CK_LIT_BOOL, core_ty_prim(pcx->core, CTY_BOOL),
                                    OP_NONE, 1, 0, NULL, 0, obl->at);
                    obl->prop = core_mk(pcx->core, CK_HOLDS, core_ty_prim(pcx->core, CTY_PROP),
                                        OP_NONE, 0, 0, &t, 1, obl->at);
                }
                if (obl->mode == MD_PROOF)
                    obl->proof = proof_build_proof_term(pcx, unit, proof_fn, obl->prop, obl->at);
            }
        }
    }
}
