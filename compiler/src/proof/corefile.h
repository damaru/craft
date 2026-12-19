#ifndef SC_PROOF_COREFILE_H
#define SC_PROOF_COREFILE_H

#include "base.h"
#include "pcx.h"

/* Core file emission (`--emit-core`) and standalone `judge` invocation
 * (`--judge`, spec/rules.md §D.3). Reports E_509 on disagreement. */

int core_file_write(const ProofCx *pcx, const ProofResult *res, const char *path);
int judge_run(ProofCx *pcx, const char *judge_bin, const char *core_path,
              const char *prelude_path, ProofResult *res);

#endif
