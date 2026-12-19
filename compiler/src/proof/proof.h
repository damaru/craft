#ifndef SC_PROOF_PROOF_H
#define SC_PROOF_PROOF_H

#include "base.h"
#include "pcx.h"

/* Top-level M7 proof/contract driver entry points. */

ProofResult *proof_run_unit(ProofCx *pcx, const struct HirUnit *unit, const struct SirUnit *sir);
bool proof_discharged(const ProofResult *res, uint32_t call_id);
void proof_dump_core(const ProofCx *pcx, const ProofResult *res, FILE *out);

/* Report & gate (M7b). */
void report_text(const ProofCx *pcx, const ProofResult *res, FILE *out);
void report_json(const ProofCx *pcx, const ProofResult *res, FILE *out);
int  gate_exit(const ProofResult *res, GateLevel require);

#endif
