#ifndef SC_CHECK_ESCAPE_H
#define SC_CHECK_ESCAPE_H

/* Universal-region and escape checks (M5e e17; spec/borrow-checker.md
 * §10.5-§10.6, §10.12; compiler/docs/sir.md "Region inference" item 6 and
 * "Diagnostic classification"; plan Design items 16, 18, 20).
 *
 * `escape_run` runs after the region solve and loan flow, inside the
 * conflict pass.  It reports:
 *
 *   E010  a universal region contains an end marker of a lifetime it does
 *         not outlive by the declared/implied bounds (the bound is missing);
 *   E017  a loan of a body-local place whose region reaches a universal end
 *         marker, or whose borrowed local reaches its `StorageDead` while
 *         the loan is still live;
 *   E001  the same local-borrow escape when the first universal-reaching
 *         flow is a store through a `mut` parameter;
 *   E014  a closure capture whose loan escapes into a universal region, or
 *         a borrow captured by an `own`/`gc` closure.
 *
 * Borrows of temporaries (source local flagged `LF_TEMP`) are left to
 * `temps_run` (e18), which reports them as E010 with a binding note. */

#include "base.h"
#include "check/check.h"
#include "check/region.h"
#include "sir/sir.h"

int escape_run(CheckCx *cx, SirBody *b, const RegionCx *rcx,
               const LoanFlow *lf);

#endif /* SC_CHECK_ESCAPE_H */
