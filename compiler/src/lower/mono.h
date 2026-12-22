#ifndef SC_LOWER_MONO_H
#define SC_LOWER_MONO_H

/* lower monomorphiser interface (D3). */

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
const ConstTerm *mono_cterm(Mono *m, const ConstTerm *c);   /* substitute the current instance's const args */
const Type *mono_ty(const Mono *m, const Type *t);
const char *mono_reqcall(Mono *m, Emit *e, const SirCall *c);
const Inst *mono_next(Mono *m);

/* Extensions used by the SIR emitter (lowering layer only). */
const Type *mono_subst_ty(const Mono *m, const Type *t);      /* mono_ty with const Mono* */
const char *mono_inst_name(Mono *m, const Inst *in);          /* cached C name of an instance */
SirBody *mono_body(Mono *m, const Inst *in);                  /* SIR body, imported @inline bodies rebuilt */
void mono_prepare_def(Mono *m, const struct HirDef *def);     /* attach/check imported generic body before naming */
const Inst *mono_current(const Mono *m);                      /* instance currently being emitted */
void mono_set_current(Mono *m, const Inst *in);
void mono_set_tyctx(Mono *m, TyCtx *tc);                      /* test/session seam */

#endif
