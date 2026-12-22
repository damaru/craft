#ifndef SC_PROOF_FACTS_FLOW_H
#define SC_PROOF_FACTS_FLOW_H

#include "base.h"
#include "core.h"
#include "facts_judge.h"
#include "pcx.h"
#include "sir/sir.h"
#include "check/facts.h"

/* Forward C.3a dataflow over the borrow checker's SirBody + BodyFacts (spec/rules.md §C.3a).
 * Propagates branch facts, kills invalidated roots on FEV_ASSIGN / FEV_MUT_LOAN /
 * FEV_RAW_EXPOSE / loop headers, and invokes `on_call` at each TM_CALL site. */

typedef struct CFactList {
    CFact *v;
    uint32_t n;
    uint32_t cap;
} CFactList;

typedef void (*FactsCallCb)(ProofCx *pcx, const SirBody *body, const BodyFacts *bf,
                            const SirTerm *call_term, const CFactList *facts,
                            const CId *local_exprs, uint32_t nlocals, void *ud);

void facts_flow_run(ProofCx *pcx, const SirBody *body, const BodyFacts *bf,
                    FactsCallCb on_call, void *ud);

CId facts_sir_operand_to_core(ProofCx *pcx, const SirBody *body,
                              const SirOperand *op, const CId *local_exprs,
                              uint32_t nlocals, Pos at);

#endif
