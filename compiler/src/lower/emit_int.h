#ifndef SC_LOWER_EMIT_INT_H
#define SC_LOWER_EMIT_INT_H

/* Private shared view of the M6c1 SIR emitter state.
   `emit.h` and `lower.h` keep `Emit` opaque to callers outside the lowering
   layer; the modules that need to read the current writer, type context or
   naming scratch state include this header.  The native slice keeps using
   `EmitCx` and is untouched. */

#include "base.h"
#include "base/arena.h"
#include "base/intern.h"
#include "lower/cnames.h"
#include "lower/cwriter.h"
#include "lower/layout.h"
#include "lower/mangle.h"
#include "lower/view.h"
#include "sema/tcfg.h"
#include "sema/types.h"

typedef struct Emit Emit;
struct HirDef;

struct Emit {
    Cw *cw;
    Cw *strict_cw;
    TyCtx *tc;
    const SirUnit *unit;
    const SirBody *body;
    const struct HirDef *fn;
    const struct Inst *inst;
    struct Mono *mono;
    Arena *arena;
    Mangler *mg;
    NameSet *hdr;
    const LayoutModel *model;
    const TargetCfg *cfg;
    const struct LowerOpts *opts;

    /* names.c scratch for the current body: locals whose SafeC names collide
       get a deterministic index suffix after the first binding. */
    const void *name_body;
    struct {
        Sym sym;
        const char *name;
    } *name_loc;
    uint32_t nname_loc, capname_loc;
};

static inline Cw *emit_get_cw(Emit *e) { return e ? e->cw : NULL; }
static inline TyCtx *emit_get_tc(Emit *e) { return e ? e->tc : NULL; }
static inline Arena *emit_get_arena(Emit *e) {
    return e ? (e->arena ? e->arena : (e->cw ? cw_arena(e->cw) : NULL)) : NULL;
}

#endif
