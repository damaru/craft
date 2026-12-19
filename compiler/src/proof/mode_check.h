#ifndef SC_PROOF_MODE_CHECK_H
#define SC_PROOF_MODE_CHECK_H

#include "base.h"
#include "core.h"
#include "obl.h"
#include "pcx.h"

/* `by check(name)` external/comptime checker interface (spec/rules.md §B.6):
 * Passes the elaborated Goal (name, params, target proposition) to a checker
 * which returns Pass, Proof(core_proof_term), or Fail(reason).
 * A returned Proof(term) is verified by Part C (`check_proof`) and stored in
 * `obl->proof` so `judge` verifies it with zero TCB growth! */

typedef enum CheckVerdictKind {
    CV_PASS = 0,
    CV_PROOF,
    CV_FAIL
} CheckVerdictKind;

typedef struct CheckGoal {
    Sym name;
    const VarId *params;
    const Sym *pnames;
    const CId *ptys;
    uint32_t np;
    CId target; /* elaborated Core proposition (PropAst) */
} CheckGoal;

typedef struct CheckVerdict {
    CheckVerdictKind kind;
    CId proof_term;     /* when CV_PROOF */
    const char *reason; /* when CV_FAIL */
} CheckVerdict;

typedef CheckVerdict (*CheckFn)(ProofCx *pcx, const CheckGoal *goal, void *ud);

/* Register a named checker callback (used for built-in tactics like
 * `std/proof.ring` and unit tests; comptime fn dispatch hooks in via Sema). */
void proof_register_checker(const char *name, CheckFn fn, void *ud);
void proof_clear_checkers(void);

#endif
