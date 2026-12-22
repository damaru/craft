#ifndef SC_LOWER_NAMES_H
#define SC_LOWER_NAMES_H

/* lower item, instance and local naming through the mangler and cnames (D6). */

#include "base.h"
#include "base/arena.h"
#include "lower/cnames.h"
#include "lower/mangle.h"
#include "sema/types.h"
#include "sir/sir.h"

typedef struct Emit Emit;
struct HirDef;
struct Inst;

const char *name_escape(Arena *a, const char *id, const NameSet *hdr);
const char *name_exact(const struct HirDef *d);
const char *name_def(Emit *e, const struct HirDef *d);
const char *name_inst(Emit *e, const struct Inst *in);
const char *name_local(Emit *e, const SirLocalDecl *local, uint32_t idx);
const char *name_block_label(Emit *e, uint32_t block);
const char *name_field(Emit *e, const struct HirDef *field);
const char *name_type_component(Emit *e, const Type *t);
const char *name_helper(Emit *e, const char *op, const Type *const *targs, uint32_t n);
/* The receiver type of a method, derived from `parent`/`self_ty` or, for an
   imported canonical declaration whose signature was never elaborated, from
   the method's type head and unit scope. */
const struct HirDef *name_method_recv(Emit *e, const struct HirDef *d);
/* Encoding of one type argument for mg_arg_type (no "sc_" prefix). */
const char *name_type_arg(Emit *e, const Type *t);

#endif
