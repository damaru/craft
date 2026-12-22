#ifndef SC_DYN_DYN_H
#define SC_DYN_DYN_H

#include "base.h"
#include "sema/hir.h"

/* M10c pragma(dynamic) front-end desugaring & DynHooks (spec/dyn.md §3, Q101). */

enum {
    HK_DYN_LIST = HK_EXT_BASE + 16,
    HK_DYN_MAP  = HK_EXT_BASE + 17,
    HK_DYN_BIN  = HK_EXT_BASE + 18,
    HK_DYN_UN   = HK_EXT_BASE + 19,
    HK_DYN_CALL = HK_EXT_BASE + 20,
    HK_DYN_METHOD = HK_EXT_BASE + 21,
    HK_DYN_INDEX = HK_EXT_BASE + 22,
    HK_DYN_PROP = HK_EXT_BASE + 23,
    HK_DYN_BOX  = HK_EXT_BASE + 24,
    HK_DYN_UNBOX = HK_EXT_BASE + 25,
    HK_DYN_TRUTHY = HK_EXT_BASE + 26
};

struct TyCtx;
struct Type;

/* True when T is the std/dyn.craft `Dyn` struct.  Used by lowering paths that
   need the dynamic operator intrinsics without a `Tc`. */
bool dyn_is_type(const struct TyCtx *tc, const struct Type *t);

struct SemaPlugin;
extern const struct SemaPlugin dyn_plugin;

void dyn_register_emit(void);
void dyn_register_all(void);

#endif
