#ifndef SC_LOWER_CTYPE_INT_H
#define SC_LOWER_CTYPE_INT_H

/* Private helper seam between ctype.c, ctype_agg.c and ctype_order.c. */

#include "base.h"
#include "lower/cwriter.h"
#include "sema/types.h"

/* A generic-argument encoding of t without the "sc_" prefix: P3i32 for a
   primitive, U... for an ADT, H... for a helper type. */
const char *cty_type_code(Cw *w, const Type *t);

/* A helper type name sc_H<op>G<args>E for the given operands. */
const char *cty_helper_name(Cw *w, const char *op, const Type *const *targs,
                            uint32_t n, const ConstTerm *const *cargs, uint32_t nc);

/* Declarator helper for wrapper members (array elements and pointer fields). */
char *cty_decl_array_member(Cw *w, const Type *elem, uint64_t n, const char *name);
char *cty_decl_ptr(Cw *w, const Type *elem, const char *name);
char *cty_decl_const_ptr(Cw *w, const Type *elem, const char *name);

/* ctype_agg.c: emit one definition (and wrapper typedefs on first use). */
void cty_agg_str(Cw *w);
void cty_agg_forward(Cw *w, const Type *t, const char *tag);
bool cty_agg_body(Cw *w, const Type *t, const char *tag);
const char *cty_agg_array(Cw *w, const Type *t);
const char *cty_agg_slice(Cw *w, const Type *t);
const char *cty_agg_tuple(Cw *w, const Type *t);
const char *cty_agg_closure(Cw *w, const Type *t);
void cty_layout_checks(Cw *w, const Type *t, const char *cname);

/* ctype_order.c: forward declarations, dependency order and one-type ensure. */
bool cty_order_ensure(Cw *w, const Type *t);
bool cty_order_roots(Cw *w, const Type *const *roots, size_t n);

/* Trait objects (generics.md §5): one C object typedef per (requirement,
   access mode) and one vtable struct typedef per requirement.  The vtable
   struct is forward-declared before the object typedefs, and defined by
   lower/vtable.c once the requirement's operations are known. */
const char *cty_dyn_name(Cw *w, const Type *t);
const char *cty_vtable_name(Cw *w, const Type *t);
const char *cty_dyn_vtable_var(Cw *w, const Type *t, const Type *payload);
const char *cty_dyn_thunk_name(Cw *w, const Type *t, const Type *payload,
                               uint32_t opi);
const char *cty_dyn_drop_thunk_name(Cw *w, const Type *t, const Type *payload);

#endif
