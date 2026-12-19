#ifndef SC_LOWER_MONO_H
#define SC_LOWER_MONO_H

/* M6c1 monomorphiser interface (D3). */

#include "base.h"
#include "base/arena.h"
#include "lower/lower.h"
#include "lower/view.h"
#include "sema/generics.h"
#include "sema/types.h"
#include "sir/sir.h"

typedef struct Mono Mono;

Mono *mono_new(Arena *a, const LowerOpts *o);
const Inst *mono_request(Mono *m, const struct HirDef *def, const Type *const *targs, size_t n,
                         const ConstTerm *const *cargs, size_t nc);
const Type *mono_ty(const Mono *m, const Type *t);
const char *mono_reqcall(Mono *m, Emit *e, const SirCall *c);
const Inst *mono_next(Mono *m);

#endif
