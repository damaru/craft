#ifndef SC_PROOF_MODES_H
#define SC_PROOF_MODES_H

#include "base.h"
#include "obl.h"
#include "pcx.h"

/* Discharge mode handlers (registered in mode_ops[] in modes.c). */
void mode_run_proof(ProofCx *pcx, Obl *obl);
void mode_run_test(ProofCx *pcx, Obl *obl);
void mode_run_assume(ProofCx *pcx, Obl *obl);
void mode_run_axiom(ProofCx *pcx, Obl *obl);
void mode_run_check(ProofCx *pcx, Obl *obl);
void mode_run_static(ProofCx *pcx, Obl *obl);
void mode_run_runtime(ProofCx *pcx, Obl *obl);

/* Collectors (invoked by proof_run_unit). */
void collect_contracts(ProofCx *pcx, const struct HirUnit *unit);
void collect_sats(ProofCx *pcx, const struct HirUnit *unit);
void collect_calls(ProofCx *pcx, const struct HirUnit *unit, const struct SirUnit *sir);

#endif
