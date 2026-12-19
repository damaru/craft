/* ==========================================================================
 * M6c1 c42: the lowering entry point (`lower_unit`), its option/diagnostic
 * plumbing and the two registration hooks the emitter exposes to later
 * milestones.
 * ========================================================================== */

#include "lower/emit_int.h"
#include "lower/mono.h"

#include <string.h>

#include "check/check.h"
#include "driver/session.h"
#include "sema/generics.h"

/* M10 replaces the entry wrapper for test mode through this pointer.  M6c2
   supplies the default `main` lowering; while it is NULL the unit emitter
   owns the default entry shape. */
static MainEmitFn g_main_emitter;

void lower_set_main_emitter(MainEmitFn fn) {
    g_main_emitter = fn;
}

MainEmitFn lower_get_main_emitter(void) {
    return g_main_emitter;
}

int lower_unit(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d,
               LowerOut *out) {
    return emit_unit_lower(o, u, a, d, out);
}
