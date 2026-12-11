#ifndef SC_LOWER_EMIT_FOREIGN_H
#define SC_LOWER_EMIT_FOREIGN_H

#include "base.h"
#include "lower/cwriter.h"
#include "sema/types.h"

typedef struct TyCtx TyCtx;
typedef struct Sema Sema;
typedef struct HirUnit HirUnit;
typedef struct HirExpr HirExpr;

/* The native slice's emitter context.  Only the pieces n20/n22 need are
   here; the full context of docs/plans/compiler-native-slice.md grows
   around it.  `err` holds the last E600-slice message ("" when none), so a
   caller can report the construct the emitter refused. */
typedef struct EmitCx {
    Cw *w;
    TyCtx *tctx;      /* declaration names and C type spellings */
    Sema *sema;       /* the in-process prelude, for the C99 header lookup */
    char err[256];
} EmitCx;

/* Adds safec_str.h when the unit mentions `str`, and safec_trap.h when it
   can reach a trapping helper.  Idempotent with ctype's own includes. */
bool emit_foreign_includes(EmitCx *cx, const HirUnit *u);

/* Emits one C prototype per bodiless foreign declaration the SafeC source
   itself declares (source 3, §13.3/Q65).  Declarations of compiler-provided
   units (sources 1/2) get no prototype: the `#include` covers them. */
bool emit_foreign_protos(EmitCx *cx, const HirUnit *u);

/* Emits a call expression for a variadic foreign call: fixed arguments,
   then the variadic ones with the C default argument promotions. */
bool emit_variadic_call(EmitCx *cx, const HirExpr *e);

#endif
