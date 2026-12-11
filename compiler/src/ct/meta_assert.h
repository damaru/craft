#ifndef SC_CT_META_ASSERT_H
#define SC_CT_META_ASSERT_H

#include "base.h"

/* M2e e13: spec/lib/meta.md §5.3, static_assert(cond, msg).
 *
 * Sugar for `when (!cond) { error(msg) }`: the condition is passed as syntax,
 * evaluated under the fuel budget, and must be a bool.  True expands to an
 * empty token (nothing in item or statement position); false stops the
 * compilation with E601 whose message is MSG followed by the source text of
 * COND.  A condition with no compile-time value or a non-bool is E511; a
 * float in it is E603 (raised by the interpreter). */

void ct_register_meta_assert(void);

#endif
