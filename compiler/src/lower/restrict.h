#ifndef SC_LOWER_RESTRICT_H
#define SC_LOWER_RESTRICT_H

/* M6c1 Q201 parameter qualifiers and freeze analysis. */

#include "base.h"
#include "sema/types.h"

typedef struct Emit Emit;
struct HirDef;

typedef enum {
    RSQ_NONE,
    RSQ_RESTRICT,
    RSQ_CONST_RESTRICT,
    RSQ_HOIST
} RestrictQual;

RestrictQual restrict_param(Emit *e, const struct HirDef *fn, const Type *param_ty);
bool ty_is_freeze(Emit *e, const Type *t);

#endif
