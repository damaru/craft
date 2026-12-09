#ifndef SC_SEMA_TYINTERN_H
#define SC_SEMA_TYINTERN_H

#include "arena.h"
#include "map.h"
#include "sema/types.h"

/* The hash-consing tables behind a TyCtx, shared by types.c, region.c and
   tyvar.c.  Keys are structural probes built in the arena; the interning
   function returns the canonical node (allocated in the arena) or the probe
   itself when it was already canonical. */
typedef struct TyIntern {
    Arena *arena;
    Map *types;        /* Type records, keyed by their components */
    Map *regions;      /* Region records */
    Map *consts;       /* ConstTerm records */
    uint32_t next_type_id;
    uint32_t next_var_id;
} TyIntern;

TyIntern *tyintern_new(Arena *a);
void tyintern_free(TyIntern *ti);
Arena *tyintern_arena(const TyIntern *ti);
uint32_t tyintern_fresh_id(TyIntern *ti);       /* dense type id, creation order */

TyIntern *tyctx_intern(TyCtx *tc);              /* the table owned by a TyCtx (types.c) */

const Type *tyintern_type(TyIntern *ti, const Type *probe);
const Region *tyintern_region(TyIntern *ti, const Region *probe);
const ConstTerm *tyintern_const(TyIntern *ti, const ConstTerm *probe);

#endif
