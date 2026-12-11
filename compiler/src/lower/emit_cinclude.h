#ifndef SC_LOWER_EMIT_CINCLUDE_H
#define SC_LOWER_EMIT_CINCLUDE_H

#include "lower/emit_foreign.h"

/* Emits one real `#include <header>` / `#include "header"` per resolved
   `cinclude`, in source order, deduped by cw_include.  It emits no
   declaration: the header supplies them (Q65 source 1).  A header outside
   the slice's whitelist is an internal E600-slice failure. */
bool emit_cinclude(EmitCx *cx, const HirUnit *u);

#endif
