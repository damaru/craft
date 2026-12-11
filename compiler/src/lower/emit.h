#ifndef SC_LOWER_EMIT_H
#define SC_LOWER_EMIT_H

/* The native slice's C emitter (plan requirement 3).  It reads typed HIR only
   through lower/view.h and writes C through lower/cwriter.h.  Statements and
   expressions are emitted into CW_FUNCS; helpers register themselves in
   CW_HELPERS.  Later tasks add fields to EmitCx without changing the entry
   points below. */

#include "base.h"
#include "lower/cwriter.h"
#include "lower/view.h"
#include "sema/tc.h"

typedef struct EmitCx {
    Cw *w;
    Tc *tc;
    const HirUnit *u;
    const HirDef *fn;
    int indent;                 /* 2 spaces per level */
    const HirExpr *tail;        /* unused by n04; reserved for tail contexts */
    /* def -> C name map; a def is identified by its interned Sym and kind. */
    Sym *nsym;
    unsigned char *nkind;
    const char **nname;
    uint32_t nnames, capnames;
} EmitCx;

bool emit_expr(EmitCx *cx, const HirExpr *e);
bool emit_block(EmitCx *cx, const HirBlock *b);
bool emit_stmt(EmitCx *cx, const HirStmt *s);

/* Emits `{ ...; target = <tail>; }`.  The tail is evaluated exactly once and
   only in emit_block_value; emit_block evaluates it as an expression
   statement.  A value block is required to have a tail. */
bool emit_block_value(EmitCx *cx, const HirBlock *b, const char *target);

/* Emits an inline E600-slice comment followed by a runtime trap expression.
   The expression has type int and is not terminated; the caller supplies a
   semicolon in statement position. */
void emit_unsupported(Cw *w, const HirExpr *e, int kind);

/* The C spelling of a def: l_ locals, p_ parameters, a mangled name for
   functions, g_ globals, d_ anything else.  Stable within one EmitCx. */
const char *emit_name(EmitCx *cx, const HirDef *d);

#endif
