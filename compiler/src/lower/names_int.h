#ifndef SC_LOWER_NAMES_INT_H
#define SC_LOWER_NAMES_INT_H

#include "base.h"
#include "base/arena.h"
#include "lower/cwriter.h"
#include "sema/types.h"

struct HirDef;

/* Shared type-argument code used by names.c and ctype.c. */
const char *name_type_arg_code(Cw *w, const Type *t);
const char *name_unit_path_of(const struct HirDef *d, const Cw *w);

#endif
