#ifndef SC_CHECK_TEMPS_H
#define SC_CHECK_TEMPS_H

/* Temporary-scope borrow check (borrowck e18; spec/language.md §7.5, Q140;
 * spec/borrow-checker.md §10.5; plan Design item 4).
 *
 * A non-place owner borrowed by `&e`/`^e`, a receiver adjustment or a
 * comparison operand is an `LF_TEMP` local whose storage ends at its
 * enclosing statement or condition. A loan of such a temporary that is
 * still live at the temporary's `ST_STORAGE_DEAD` escapes its scope: E010
 * with a note suggesting a binding for the owner. The conflict pass also
 * consults `temps_loan_escapes` so a drop of the temporary at the end of its
 * statement is not reported as a plain E001 matrix conflict. */

#include "base.h"
#include "check/check.h"
#include "check/region.h"
#include "sir/sir.h"

/* True when LOAN borrows a temporary and is live at that temporary's
 * `ST_STORAGE_DEAD`. */
bool temps_loan_escapes(const SirBody *b, const RegionCx *rcx,
                        const LoanFlow *lf, SirLoan loan);
int temps_run(CheckCx *cx, SirBody *b, const RegionCx *rcx,
              const LoanFlow *lf);

#endif /* SC_CHECK_TEMPS_H */
