#ifndef SC_CT_CT_MATERIALISE_H
#define SC_CT_CT_MATERIALISE_H

#include "ct.h"

/* M2e e16: bridge a compile-time value to HIR.  A value that can be
   represented as an expression is written to OUT->out_expr with a ground
   Type; an unrepresentable value is refused (2) without a diagnostic, and a
   value whose construction failed after a diagnostic is 1.  The syntax
   categories (tokens, types) are not values: the splice path builds their
   HIR, so they are refused here. */
int ct_materialise(Sema *s, const CtVal *v, HirScope *scope, Expansion *out);

#endif
