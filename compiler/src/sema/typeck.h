#ifndef SC_SEMA_TYPECK_H
#define SC_SEMA_TYPECK_H

#include "sema/sema.h"

/* M3's sema plugin: installs the TyCtx, Tc, re-entrant item_type/expr_width
   hooks and the typed-HIR dump printer (task B28). */
extern const SemaPlugin typeck_plugin;

#endif
