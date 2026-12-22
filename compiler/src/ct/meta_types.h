#ifndef SC_CT_META_TYPES_H
#define SC_CT_META_TYPES_H

#include "base.h"

/* std/meta §5.1-§5.2: kind_of, type_name, fields_of, variants_of,
 * underlying_of, params_of, uses_param.
 *
 * Value model (value.h):
 *   kind_of      CV_ENUM over the meta TypeKind declaration (variant index
 *                equals the TypeKind declaration order).
 *   type_name    CV_STR, the diagnostic spelling from ty_str_buf.
 *   fields_of    CV_SLICE of CV_STRUCT; each CV_STRUCT carries the meta.Field
 *                declaration (when the front end can declare it) and the five
 *                fields name, id, ty, index, is_pub in that order.
 *   variants_of  CV_SLICE of CV_STRUCT over meta.Variant:
 *                name, id, tag, value, payload (payload a CV_SLICE of CV_TYPE).
 *   params_of    CV_SLICE of CV_STRUCT over meta.Param: name, id, kind, plus a
 *                hidden fourth CV_TYPE element holding an HT_PARAM HirTy whose
 *                def is the declaring parameter (uses_param reads it).
 *   underlying_of CV_TYPE carrying an HT_NAME HirTy with the resolved Type in
 *                `.ty` (the form ct_materialise and expansion both accept).
 *   uses_param   CV_BOOL.
 *
 * Fuel (meta.md §5): every structure query is one step regardless of the
 * number of fields, variants or parameters; type_name pays one step plus one
 * per 64 bytes, matching the string rule of §5.7. */

void ct_register_meta_types(void);

/* The std/meta declaration NAME of the loaded meta unit, or NULL when the
 * front end could not declare it (see the header comment of std/meta.craft).
 * meta_cat.c builds its Cat values over that declaration; this is the one
 * lookup that knows which module is std/meta, so it is shared. */
typedef struct Sema Sema;
typedef struct HirDef HirDef;
HirDef *ct_meta_decl(Sema *s, const char *name);

#endif
