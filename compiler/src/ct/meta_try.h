#ifndef SC_CT_META_TRY_H
#define SC_CT_META_TRY_H

#include "base.h"

/* std/meta recoverable failure (ISS-147).
 *
 *   pub comptime fn try_eval(e: expr) -> Option(token);
 *   pub comptime fn last_error() -> str(static);
 *
 * `try_eval` evaluates the argument's syntax in the current scope under the
 * ordinary fuel and depth budget.  A *trap* -- error(), a meta misuse, an
 * arithmetic trap, a pattern mismatch -- does not abort the compile: the
 * diagnostic is not reported, the CtCtx is put back exactly where the attempt
 * started, the result is `Option.None`, and `last_error()` holds the inner
 * diagnostic's text so the macro can re-raise it with its own context:
 *
 *   if try_eval(e) == Option.None {
 *       error(concat("expected i32: ", last_error()));
 *   }
 *
 * The line to hold: fuel and depth exhaustion stay fatal.  They report E600
 * through sema_diag, not through ct_trap, so the attempt is not recoverable
 * and the compile fails -- a macro loop that hides an unbounded expansion is
 * worse than a hard error.
 *
 * `Option.Some` carries the token the argument evaluated to (the value itself
 * when it is a token, otherwise the argument's own syntax); the tag is what a
 * compile-time `if` can compare today, since the evaluator has no `match`.
 *
 * Fuel: one step per call plus the evaluated argument's own cost. */

void ct_register_meta_try(void);

#endif
