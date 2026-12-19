#ifndef SC_PROOF_SSA_MUT_H
#define SC_PROOF_SSA_MUT_H

#include "base.h"
#include "core.h"
#include "pcx.h"

/* SSA state-passing translation for C.5-pure `mut` functions
 * (old-and-mut-contracts §2.2):
 *
 * A pure function `fn f(x: ^A, y: B) -> R` whose only side effects are writes
 * to local `var`s and its own `mut` parameters lowers to a pure Core function
 * `(A, B) -> (R, A)` where `old(*x)` is input `A` and `*x` at return is
 * output `A'`. */

bool fn_has_mut_params(const CFn *fn);
CFn *ssa_lower_mut_fn(ProofCx *pcx, const CFn *fn);

#endif
