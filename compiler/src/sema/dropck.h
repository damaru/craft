#ifndef SC_SEMA_DROPCK_H
#define SC_SEMA_DROPCK_H

/* Drop-check soundness (ISS-705, Q192/Q207): `pragma(may_dangle(P))` on an
   `unsafe satisfy` of `Drop`, and the compiler-computed `may_dangle` bitmask
   of a `Drop` satisfaction.  The bitmask is indexed by the position of a
   parameter in the satisfaction's `(generics ...)` list; bit `i` set means
   parameter `i` is `may_dangle` (spec/borrow-checker.md §10.4). */

#include "base.h"
#include "sema/hir.h"

/* Result of dropck_may_dangle_param. */
enum { DROPCK_NOT_PARAM = -1, DROPCK_NOT_TYPE = -2, DROPCK_IN_WHERE = -3 };

bool dropck_is_drop_sat(Sema *s, const HirDef *satdef);
int  dropck_may_dangle_param(Sema *s, const HirDef *satdef, Sym name);
uint32_t dropck_may_dangle_mask(Sema *s, const HirDef *satdef);

#endif
