#ifndef SC_EMIT_MANGLE_H
#define SC_EMIT_MANGLE_H

#include "base.h"
#include "base/arena.h"

/* Reversible C name encoding of spec/language.md §6.8 and Q70. */
typedef struct Mangler Mangler;                              /* conc uses this name */
typedef enum { MK_UNIT = 'U', MK_FN = 'F', MK_TYPE = 'T', MK_METHOD = 'M', MK_HELPER = 'H' } MangleKind;

Mangler *mg_new(Arena *a);
void mg_reset(Mangler *m);
void mg_unit_path(Mangler *m, const char *canon);            /* "geom/shapes.craft" -> U4geomU6shapesU2sc; '-' -> _2d */
void mg_comp(Mangler *m, MangleKind k, const char *ident);
void mg_gen_begin(Mangler *m);
void mg_arg_type(Mangler *m, const char *mangled_no_prefix); /* a type argument by its own path without "sc_" */
void mg_arg_prim(Mangler *m, const char *name);              /* P3i32 */
void mg_arg_const(Mangler *m, int64_t v, bool is_unsigned);  /* C42, Cn5 */
void mg_helper(Mangler *m, const char *op);                  /* H + op; operand types follow as generic arguments: sc_H3divGP3i32E */
void mg_gen_end(Mangler *m);
const char *mg_finish(Mangler *m);                           /* "sc_" + encoding, arena-owned */
size_t demangle(const char *name, char *out, size_t cap);    /* unit.Type.method<args>; unmangled names pass through */

#endif
