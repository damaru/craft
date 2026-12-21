#include "from_hir.h"

#include <string.h>

#include "syntax/ast.h"

void collect_laws(ProofCx *pcx, const HirUnit *unit) {
    uint32_t i, j;

    if (!pcx || !unit)
        return;

    /* Pass 1: translate admissible pure functions in the unit into Core CFn
     * so laws can unfold/evaluate them.  Policy diagnostics here are silent:
     * a unit can contain ordinary safe functions that C.5 would not admit
     * (foreign calls, raw pointers, generic type parameters) without using
     * them in any law or contract.  A function that a law or contract
     * actually names is checked at that use site, where E503/E513 points at
     * the offending expression. */
    {
        bool saved_quiet = pcx->quiet;

        pcx->quiet = true;
        for (i = 0; i < unit->items.n; i++) {
            const HirDef *d = unit->items.v[i];
            if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
                continue;
            if (d->flags & (DF_UNSAFE | DF_FOREIGN | DF_DIVERGES | DF_COMPTIME_ONLY))
                continue;
            (void)tr_fn(pcx, d, FM_TEST);
        }
        pcx->quiet = saved_quiet;
    }

    /* Pass 2: collect DK_LAW items into Obl records. */
    for (i = 0; i < unit->items.n; i++) {
        const HirDef *d = unit->items.v[i];
        Obl *obl;
        TrEnv env;
        const Node *ast;
        Sym proof_fn = 0;
        FromMode fm;

        if (!d || d->kind != DK_LAW)
            continue;

        obl = proof_cx_add_obl(pcx);
        obl->origin = OR_LAW;
        obl->name = d->name;
        obl->qname = proof_make_qname(pcx, unit, d->name);
        obl->at = d->pos;
        obl->src = d;

        ast = d->ast;
        obl->mode = proof_parse_discharge(pcx, ast ? ast->b : NULL,
                                          &obl->domain, &obl->reason, &proof_fn);
        obl->main_only = (obl->mode == MD_PROOF) ? 1 : 0;
        fm = (obl->mode == MD_TEST) ? FM_TEST : FM_PROOF;

        tr_env_init(&env, d->name);
        if (ast && ast->list.n > 0) {
            obl->np = ast->list.n;
            obl->params = (VarId *)arena_alloc(pcx->ar, obl->np * sizeof(VarId));
            obl->pnames = (Sym *)arena_alloc(pcx->ar, obl->np * sizeof(Sym));
            obl->ptys   = (CId *)arena_alloc(pcx->ar, obl->np * sizeof(CId));
            for (j = 0; j < obl->np; j++) {
                const Node *pn = ast->list.v[j];
                obl->params[j] = proof_cx_fresh_var(pcx);
                obl->pnames[j] = pn ? pn->name : 0;
                obl->ptys[j]   = proof_ast_ty(pcx, pn ? pn->a : NULL, fm, d->name);
                tr_env_push(&env, NULL, obl->pnames[j], obl->params[j], obl->ptys[j]);
            }
        }
        obl->prop = tr_prop_node(pcx, d->as.law.prop ? d->as.law.prop : (ast ? ast->a : NULL), &env);
        if (obl->mode == MD_PROOF)
            obl->proof = proof_build_proof_term(pcx, unit, proof_fn, obl->prop, d->pos);
        tr_env_free(&env);
    }
}
