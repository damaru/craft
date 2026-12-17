#ifndef SC_CHECK_UNSAFE_SETJMP_H
#define SC_CHECK_UNSAFE_SETJMP_H

/* `setjmp` boundary check (M5d d15; spec/errors.md §5, spec/language.md
 * §15.2 E407, compiler/docs/sir.md "Unsafe boundary").
 *
 * `unsafe_setjmp_check` is called from `unsafe_run` (d14) and reports E407:
 *
 *   - a `setjmp` call (`IN_SETJMP`) outside the C99 7.13.1.1 positions:
 *     the whole controlling expression of `if`, `match` or `while` (alone,
 *     compared with an integer constant expression, or the operand of `!`
 *     in such a position), or an expression statement on its own; a
 *     transparent `unsafe { setjmp(...) }` block counts as the call, while a
 *     block with any other content or a nested transparent block does not;
 *     a `match` on `setjmp` may use only literal arms plus a default, so a
 *     binding pattern, a guard or a default naming the value is E407;
 *   - a function that calls `setjmp` declares an owner local (`own(T)` or a
 *     type needing a drop) or contains a `defer`.
 *
 * The check works on the SIR of one body: the call's result local is traced
 * through the only value uses C99 allows (a comparison against a constant,
 * `!`, and a direct condition/scrutinee switch), and the enclosing `unsafe`
 * block markers are scanned for nested or extra content.  The owner/defer
 * rule fires once per offending local or defer site in a body that contains
 * a `setjmp` call.
 *
 * Returns the number of E407 diagnostics added. */

#include "base.h"
#include "sir/sir.h"

typedef struct CheckCx CheckCx;

/* True when B contains a TM_CALL of IN_SETJMP in any block. */
bool unsafe_setjmp_in_body(const SirBody *b);

/* Run the E407 checks over B; returns the number of diagnostics added. */
uint32_t unsafe_setjmp_check(CheckCx *cx, const SirBody *b);

#endif /* SC_CHECK_UNSAFE_SETJMP_H */
