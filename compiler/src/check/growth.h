#ifndef SC_CHECK_GROWTH_H
#define SC_CHECK_GROWTH_H

/* Growth/reallocation call recognition (borrowck e20; spec/language.md §11.6,
 * spec/borrow-checker.md §10.4 "Diagnostic classification";
 * compiler/docs/sir.md "Conflicts"; plan Open question 5).
 *
 * `tab/growth.def` lists the qualified `unit.Type.method` names of the
 * `std/vec` and `std/map` methods that may reallocate. A conflict between
 * such a call and a live element borrow is E015 instead of E001. */

#include <stddef.h>

#include "base.h"
#include "access.h"
#include "check/check.h"
#include "sir/sir.h"

/* Qualified spelling `unit.Type.method` of the callee of CALL when it is a
 * growth call (a row of tab/growth.def); returns true and fills NAME when it
 * matches. */
bool growth_call_name(CheckCx *cx, const SirBody *b, const SirTerm *call,
                      char *name, size_t cap);

/* True when LOAN is an element borrow of its container: either its place is
 * an element projection, or it is a receiver/argument borrow of a call that
 * returns a borrow or slice view. */
bool growth_loan_is_element(const SirBody *b, SirLoan loan);

/* True when the access ACT on a growth CALL terminator is the growth call's
 * exclusive access to its container (activation or exclusive borrow of the
 * receiver/place), so a conflict with an element borrow is the growth
 * case. */
bool growth_access_conflicts(const SirBody *b, const SirTerm *call,
                             const Access *act);

#endif /* SC_CHECK_GROWTH_H */
