#ifndef SC_CHECK_DIAG_BORROW_H
#define SC_CHECK_DIAG_BORROW_H

/* Shared borrow-conflict diagnostic text (borrowck e19; spec/borrow-checker.md
 * §10.4 "Diagnostics"; compiler/docs/sir.md "Diagnostic classification").
 *
 * `diag_borrow_conflict` emits one E001 (or, for a growth call with an
 * element borrow, E015) diagnostic naming:
 *   - the accessed place and its root place,
 *   - the conflicting loan, its kind, place and root place,
 *   - the loan's creation line and its next use (or last live point),
 *   - the CFG block path from the loan's creation to the conflict,
 * and the region constraint chain through `region_explain`. */

#include <stddef.h>

#include "base.h"
#include "diag.h"
#include "check/check.h"
#include "check/region.h"
#include "sir/sir.h"

typedef struct BorrowDiag {
    CheckCx *cx;
    const SirBody *b;
    const RegionCx *rcx;
    const LoanFlow *lf;
    const SirPlace *accessed;   /* accessed place */
    uint8_t action;             /* AccessAction of the access */
    uint8_t loan_kind;          /* SirLoanInfo.kind */
    bool mut_eff;               /* loan is effectively Mut at this point */
    bool loan_two_phase;
    Pos at;                     /* conflict position */
    SirLoan loan;
    RVar loan_var;              /* loan region variable or SIR_NONE */
    SirPt pt;                   /* conflict point */
    unsigned code;              /* E_001 or E_015 */
    const char *growth_name;    /* qualified growth callee for E_015 */
} BorrowDiag;

/* Emit the diagnostic and its notes; returns the main diagnostic id. */
DiagId diag_borrow_conflict(const BorrowDiag *d);

#endif /* SC_CHECK_DIAG_BORROW_H */
