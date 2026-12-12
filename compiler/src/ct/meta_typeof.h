#ifndef SC_CT_META_TYPEOF_H
#define SC_CT_META_TYPEOF_H

#include "base.h"

/* std/meta `type_of(e: expr) -> type` (spec/lib/meta.md §5.9, Q199).
 *
 * The argument is the syntax the caller wrote, not a value: it is typed with
 * check_expr in no-effect mode -- no use mode, move, loan or temporary is
 * recorded, exactly as `typeof` does -- and the checked type is returned as a
 * CV_TYPE, so `const U: type = type_of(x)`, `sizeof(type_of(x))`,
 * `type_name(type_of(x))` and `static_assert(type_of(x) == i32, ...)` all
 * accept it.
 *
 * The result is region-elided (`t->shape`, the form `typeof` prints and
 * `type_name` spells): a `ref`, `mut`, `slice`, `slice_mut`, `str` or a
 * borrow of a `dyn` comes back without its region, so two lifetimes cannot
 * defeat an equality.
 *
 * A type that mentions an abstract item parameter (TF_HAS_PARAM) is E609, the
 * same code `sizeof`/`alignof` use for an abstract type.  An argument that
 * fails to type-check reports its own diagnostic at its real position; no
 * second diagnostic is added here.
 *
 * Fuel: one step for the call, one for the argument's expression build and one
 * per 64 bytes of a name printed into a diagnostic. */

void ct_register_meta_typeof(void);

#endif
