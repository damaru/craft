#ifndef SC_LOWER_EMIT_H
#define SC_LOWER_EMIT_H

/* The native slice's emitter (plan requirements 3 and 4).  It reads typed HIR
   only through lower/view.h and spells types through lower/ctype.h; it never
   includes sema/hir.h.  Output goes through lower/cwriter.h: expressions and
   statements into CW_FUNCS, helper definitions into CW_HELPERS, aggregate
   definitions into CW_TYPES. */

#include "base.h"
#include "base/arena.h"
#include "base/strbuf.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/layout.h"
#include "lower/mangle.h"
#include "lower/view.h"
#include "sema/tc.h"
#include "sema/types.h"

typedef struct HirUnit HirUnit;
typedef struct HirExpr HirExpr;

typedef struct EmitCx {
    Cw *w;                      /* the M6b writer, one per unit */
    Tc *tc;                     /* for names and the type layer */
    const HirUnit *u;
    const HirDef *fn;           /* the function being emitted */
    int indent;                 /* 2 spaces per level */
    const HirExpr *tail;        /* reserved for tail contexts */
    /* def -> C name map; a def is identified by its interned Sym and kind. */
    Sym *nsym;
    unsigned char *nkind;
    const char **nname;
    uint32_t nnames, capnames;
    /* Fields used by emit_type.c (aggregate definitions and literals). */
    Arena *arena;
    TyCtx *tctx;
    const LayoutModel *model;
    const TargetCfg *tcfg;
    Mangler *mg;
    Sb *out;                    /* expression text sink for emit_struct_lit */
} EmitCx;

bool emit_expr(EmitCx *cx, const HirExpr *e);
bool emit_block(EmitCx *cx, const HirBlock *b);
bool emit_stmt(EmitCx *cx, const HirStmt *s);

/* Emits `{ ...; target = <tail>; }`.  The tail is evaluated exactly once and
   only here; emit_block evaluates it as an expression statement.  A value
   block is required to have a tail. */
bool emit_block_value(EmitCx *cx, const HirBlock *b, const char *target);

/* Emits an inline E600-slice comment followed by a runtime trap expression.
   The expression has type int and is not terminated; the caller supplies a
   semicolon in statement position. */
void emit_unsupported(Cw *w, const HirExpr *e, int kind);

/* The C spelling of a def: l_ locals, p_ parameters, a mangled name for
   functions, g_ globals, d_ anything else.  Stable within one EmitCx. */
const char *emit_name(EmitCx *cx, const HirDef *d);

/* Emits `<tag>` definitions for every struct, union and enum reachable from the
   unit's items into CW_TYPES, in dependency order, and registers their layout
   assertions.  A by-value definition cycle is reported as a comment and returns
   false rather than emitting invalid C.  A no-op for units with no aggregates. */
bool emit_type_defs(EmitCx *cx, const HirUnit *u);

/* Appends the C expression for e to cx->out: a struct literal as a compound
   literal, struct field access, tuple-field access, or an enum variant
   construction (including a payload union).  Returns false on a construct this
   task does not spell yet. */
bool emit_struct_lit(EmitCx *cx, const HirExpr *e);

#endif
