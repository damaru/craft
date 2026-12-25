#ifndef SC_LOWER_VTABLE_H
#define SC_LOWER_VTABLE_H
#include "base.h"
#include "lower/emit.h"
#include "lower/lower.h"
typedef struct VTableInfo VTableInfo;
bool emit_dyn_coerce(Emit *e, const SirPlace *dst, const SirRvalue *rv);
const char *emit_vtable_for(Emit *e, const Type *t, const struct HirDef *req);
const char *emit_dyn_op_call(struct Mono *m, Emit *e, const SirCall *c,
                             const struct HirDef *opdef, const Type *dyn);
void emit_vtable_type_for_dyn(Emit *e, const Type *dyn);
#endif
