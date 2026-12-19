#ifndef SC_DYN_DYN_H
#define SC_DYN_DYN_H

#include "base.h"
#include "sema/hir.h"

/* M10c pragma(dynamic) front-end desugaring & DynHooks (spec/dyn.md §3, Q101). */

enum {
    HK_DYN_LIST = HK_EXT_BASE + 16,
    HK_DYN_MAP  = HK_EXT_BASE + 17
};

struct SemaPlugin;
extern const struct SemaPlugin dyn_plugin;

void dyn_register_emit(void);
void dyn_register_all(void);

#endif
