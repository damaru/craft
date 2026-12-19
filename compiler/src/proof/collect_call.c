#include "modes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "facts_flow.h"
#include "facts_judge.h"
#include "from_hir.h"

static uint32_t find_fact_idx(const CFactList *facts, const CFact *leaf) {
    uint32_t i;

    if (!facts || !leaf)
        return 0;
    for (i = 0; i < facts->n; i++)
        if (&facts->v[i] == leaf)
            return i;
    return 0;
}

static Sym make_call_obl_sym(ProofCx *pcx, Sym callee, uint32_t call_id, uint32_t req_idx) {
    const char *nm = (callee && pcx->in) ? intern_str(pcx->in, callee, NULL) : "call";
    char buf[160];

    snprintf(buf, sizeof buf, "%s$call_%u_req_%u", nm ? nm : "call", call_id, req_idx);
    return intern(pcx->in, buf, strlen(buf));
}

static void on_call_site(ProofCx *pcx, const SirBody *body, const BodyFacts *bf,
                         const SirTerm *call_term, const CFactList *facts,
                         const CId *local_exprs, uint32_t nlocals, void *ud) {
    const HirDef *cal_def;
    const FnReq *fr;
    uint32_t r, k;
    bool all_discharged = true;

    (void)bf;
    (void)ud;
    if (!call_term || call_term->u.call.callee.kind != CL_FN)
        return;
    cal_def = call_term->u.call.callee.def;
    if (!cal_def || !cal_def->name)
        return;
    fr = proof_cx_find_fn_req(pcx, cal_def->name);
    if (!fr || fr->nreqs == 0)
        return;

    for (r = 0; r < fr->nreqs; r++) {
        CId inst = fr->reqs[r];
        Deriv *d;

        for (k = 0; k < fr->np && k < call_term->u.call.nargs; k++) {
            CId arg_c = facts_sir_operand_to_core(pcx, body, &call_term->u.call.args[k],
                                                  local_exprs, nlocals, call_term->org.pos);
            if (arg_c)
                inst = core_subst(pcx->core, inst, fr->params[k], arg_c);
        }

        d = facts_judge(pcx->ar, pcx->core, facts->v, facts->n, inst, true);
        if (d) {
            DCert dc;
            memset(&dc, 0, sizeof dc);
            dc.call_id = call_term->org.hir;
            dc.callee = cal_def->name;
            dc.req = inst;
            dc.rule = (uint8_t)d->r;
            dc.fact_idx = (d->r == DR_FACT) ? find_fact_idx(facts, d->leaf) : 0;
            if (facts->n > 0) {
                uint32_t fi;
                dc.facts = (CId *)arena_alloc(pcx->ar, facts->n * sizeof(CId));
                dc.fvals = (uint8_t *)arena_alloc(pcx->ar, facts->n * sizeof(uint8_t));
                dc.nfacts = facts->n;
                for (fi = 0; fi < facts->n; fi++) {
                    dc.facts[fi] = facts->v[fi].term;
                    dc.fvals[fi] = facts->v[fi].val ? 1 : 0;
                }
            }
            proof_cx_add_dcert(pcx, dc);
        } else {
            Obl *obl;
            all_discharged = false;
            obl = proof_cx_add_obl(pcx);
            obl->origin = OR_CALL_REQ;
            obl->name = make_call_obl_sym(pcx, cal_def->name, call_term->org.hir, r);
            obl->qname = proof_make_qname(pcx, pcx->unit, obl->name);
            obl->at = call_term->org.pos;
            obl->mode = MD_RUNTIME;
            obl->prop = core_mk(pcx->core, CK_HOLDS, core_ty_prim(pcx->core, CTY_PROP),
                                OP_NONE, 0, 0, &inst, 1, call_term->org.pos);
        }
    }

    if (all_discharged && call_term->org.hir != 0)
        proof_cx_mark_discharged(pcx, call_term->org.hir);
}

void collect_calls(ProofCx *pcx, const struct HirUnit *unit, const struct SirUnit *sir) {
    uint32_t i;

    (void)unit;
    if (!pcx || !sir || sir->nbodies == 0 || pcx->nfn_reqs == 0)
        return;

    for (i = 0; i < sir->nbodies; i++) {
        const SirBody *b = sir->bodies[i];
        const BodyFacts *bf = sir->facts ? sir->facts[i] : NULL;
        if (!b)
            continue;
        facts_flow_run(pcx, b, bf, on_call_site, NULL);
    }
}
