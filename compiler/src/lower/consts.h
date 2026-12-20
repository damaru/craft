#ifndef SC_LOWER_CONSTS_H
#define SC_LOWER_CONSTS_H

/* M6c1 constants: CtVal to C initialisers, static data and the top-level
   const/var qualification rules (Q155, Q161). */

#include "base.h"
#include "base/arena.h"
#include "ct/value.h"
#include "lower/cwriter.h"
#include "lower/view.h"
#include "sema/types.h"

typedef struct Emit Emit;

/* A top-level const or var item's C definition.  Returns the name of the
   emitted data string (arena-owned) or NULL when the initialiser cannot be
   spelled.  The whole declaration is appended to CW_DATA. */
const char *const_static_decl(Emit *e, const HirDef *d);

/* Extern declaration for a public top-level const/var referenced from
   another unit (no-op in its declaring unit or for private/foreign data). */
void emit_global_ref(Emit *e, const HirDef *d);

/* C initialiser text for a CtVal at type ty. */
const char *const_cval_init(Cw *w, const CtVal *v, const Type *ty);

/* Q161 float constant spelling: hexadecimal for finite values, SC_INF_* /
   SC_NAN_* for non-finite ones (never a division and never <math.h>). */
const char *const_float_lit(Cw *w, double v, bool is_f32);

/* A string literal/byte string static array; returns its C name. */
const char *const_bytes_static(Cw *w, const uint8_t *p, size_t n, bool nul);

/* Q155: a type containing an interior-mutable type anywhere inside. */
bool const_type_interior(Cw *w, const Type *t);

/* Consult registered const-constructor emitters (M9) before the CtVal path. */
bool const_try_registered(Emit *e, const HirExpr *init, const Type *ty);

#endif
