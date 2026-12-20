#ifndef SC_SEMA_TYINTERN_H
#define SC_SEMA_TYINTERN_H

#include "arena.h"
#include "map.h"
#include "sema/types.h"

/* The hash-consing tables behind a TyCtx, shared by types.c, region.c and
   tyvar.c.  Keys are structural probes; the interning function returns the
   canonical node (allocated in the arena) or the probe's match.  The maps are
   created by tyintern_new and keyed by the component hash/eq in types.c. */
typedef struct TyIntern {
    Arena *arena;
    Map *types;        /* Type records, keyed by their components */
    Map *regions;      /* Region records; holds the canonical `elided` below */
    Map *consts;       /* ConstTerm records */
    Map *cvars;        /* CONST_VAR -> bound ConstTerm (pointer keys) */
    Region elided;     /* the single RG_ELIDED node; region_elided returns it */
    uint32_t next_type_id;
    uint32_t next_var_id;
    uint32_t next_cvar_id;
} TyIntern;

TyIntern *tyintern_new(Arena *a);
void tyintern_free(TyIntern *ti);
Arena *tyintern_arena(const TyIntern *ti);
uint32_t tyintern_fresh_id(TyIntern *ti);       /* dense type id, creation order */

TyIntern *tyctx_intern(TyCtx *tc);              /* the table owned by a TyCtx (types.c) */
ParamOracle tyctx_param_oracle(const TyCtx *tc, void **self);  /* traits.c/tyvar.c */

const Type *tyintern_type(TyIntern *ti, const Type *probe);
const Region *tyintern_region(TyIntern *ti, const Region *probe);
const ConstTerm *tyintern_const(TyIntern *ti, const ConstTerm *probe);

#endif
