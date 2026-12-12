#ifndef SC_CT_META_CAT_H
#define SC_CT_META_CAT_H

#include "base.h"

/* std/meta token categories: category, fits, cat_name.
 *
 * Value model (value.h), matching the TypeKind/ParamKind results of
 * meta_types.c:
 *   category  CV_ENUM over the meta Cat declaration; the variant index is the
 *             Cat declaration order and equals the index in cat_rows[].
 *   fits      CV_BOOL: the very rules of expand_call.c's ct_cat_fits, which is
 *             where the compiler itself decides whether a value of one
 *             category may stand in a position of another.  Equality of
 *             categories is NOT the rule: an identifier fits everything, a
 *             block fits an expression, and Item/Items fit each other.
 *   cat_name  CV_STR, the diagnostic spelling ("expression", "item", ...).
 *
 * A token with no category (`cat <= 0`: PC_FILE, one of the internal list
 * categories, or a token born from a value rather than from written syntax)
 * reports Cat.None, and Cat.None fits every category and is fit by every
 * category, because an unknown category is not evidence of a mismatch -- the
 * same reading ct_cat_fits gives it.
 *
 * Fuel (meta.md §5): each of the three is one step, plus one per 64 bytes of
 * a returned name. */

void ct_register_meta_cat(void);

#endif
