#ifndef SC_PROOF_CHECK_H
#define SC_PROOF_CHECK_H

#include "base.h"
#include "core.h"
#include "norm.h"
#include "obl.h"
#include "pcx.h"

/* Bidirectional C.2 proof-term checker (spec/rules.md §C.2):
 * checks refl, rewrite, absurd, plam, papp, lemma, ih, consth, match/if
 * case refinement, and todo(). */

typedef struct ProofGoal {
    Sym law_name;
    CId prop;
    const VarId *params;
    const CId *ptys;
    uint32_t np;
    CId *hyps;
    Sym *hnames;
    uint32_t nh;
    bool has_todo;
} ProofGoal;

bool check_proof(NormCx *ncx, CId proof, ProofGoal *goal, Fail **out_fail);

#endif
