#ifndef SC_LOWER_EMIT_FOREIGN_H
#define SC_LOWER_EMIT_FOREIGN_H

#include "base.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "sema/types.h"

typedef struct TyCtx TyCtx;
typedef struct Sema Sema;
typedef struct HirUnit HirUnit;
typedef struct HirExpr HirExpr;

/* The emitter context is defined once, in lower/emit.h.  This header used to
   declare its own smaller `struct EmitCx`, which was a landmine: two
   translation units disagreeing about one tag's layout, and a caller reading
   `sema` at the offset of `tc`.  emit.h owns the type now, and the fields
   n20/n22 need (`sema`, `err`) live there. */

/* Adds craft_str.h when the unit mentions `str`, and craft_trap.h when it
   can reach a trapping helper.  Idempotent with ctype's own includes. */
bool emit_foreign_includes(EmitCx *cx, const HirUnit *u);

/* Emits one C prototype per bodiless foreign declaration the Craft source
   itself declares (source 3, §13.3/Q65).  Declarations of compiler-provided
   units (sources 1/2) get no prototype: the `#include` covers them. */
bool emit_foreign_protos(EmitCx *cx, const HirUnit *u);

/* The C default argument promotion (`int` / `double`) for one variadic
   argument type, or NULL when the type needs no cast.  The real call path in
   emit_expr.c is the one consumer, so the table cannot drift. */
const char *emit_variadic_promotion(const Type *t);

#endif
