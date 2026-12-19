#ifndef SC_PROOF_TERMIN_H
#define SC_PROOF_TERMIN_H

#include "base.h"
#include "core.h"
#include "norm.h"
#include "pcx.h"

/* C.4 termination checks (spec/rules.md §C.4, Q90, Q91):
 * - Proof-def structural / arithmetic decrease rules
 * - Loop decreases(e) Q91 patterns
 * - Call-graph SCC analysis for unfolded functions */

typedef struct Measure {
    Sym name;
    uint32_t pos;
} Measure;

typedef struct Scc {
    Sym *members;
    uint32_t n;
    Measure *m;
    bool ok;
} Scc;

bool term_proof_arg_smaller(const NormCx *ncx, VarId param, CId param_ty, CId arg);
bool term_loop_ok(const NormCx *ncx, CId loop_node, const char **why);
Scc *term_sccs(ProofCx *pcx, const CFn *const *fns, size_t n, uint32_t *nscc);

#endif
