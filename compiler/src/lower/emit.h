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

#include "driver/options.h"

/* The driver's option set, read-only.  It had no `CliOpts` name of its own;
   this alias keeps the emitter's entry-point signature free of `Options`. */
typedef Options CliOpts;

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
    const void **nrecv;
    uint32_t nnames, capnames;
    /* Fields used by emit_type.c (aggregate definitions and literals). */
    Arena *arena;
    TyCtx *tctx;
    const LayoutModel *model;
    const TargetCfg *tcfg;
    Mangler *mg;
    uint32_t ntemp;             /* n12/n13: scrutinee and label counter */
    /* n20/n22: the in-process Sema (the C99 table lookup and the
       provided-unit test), and the last E600-slice message ("" when none). */
    Sema *sema;
    char err[256];
    /* B4 (slice-carry-b): emitted sc_slit_* names and their bytes, so a hash
       collision can be detected instead of silently merging two literals.
       Private to emit_expr.c. */
    void *lits;
    uint32_t nlits, caplits;
    /* n-iso: range bounds that carry an effect are hoisted to size_t
       temporaries at the enclosing statement, in source order, because C
       leaves argument evaluation order unspecified.  view_read consults this
       table instead of rendering such a bound in place. */
    struct {
        const HirExpr *e;
        const char *lo;         /* NULL when the lower bound is implicit */
        const char *hi;         /* NULL when the upper bound is implicit */
    } vb[16];
    uint32_t nvb;
    /* ISS-164: set while lowering a file-scope initialiser.  C99 6.6p7
       requires an object with static storage duration to be initialised by a
       constant expression, and a compound literal is not one (gcc's
       "initializer element is not constant" is the diagnosis).  The aggregate
       renderers read this flag and write the brace initialiser form instead of
       a compound literal, recursively, because every element of a brace list
       is itself in initialiser position. */
    bool static_init;
} EmitCx;

/* Hoists every effectful range bound in E (and its subexpressions) into
   size_t temporaries emitted as statements before the current statement, so
   each bound is evaluated once and in source order.  Returns false when a
   bound cannot be rendered, so the caller stays on the E600-slice path. */
bool emit_hoist_bounds(EmitCx *cx, const HirExpr *e);

bool emit_expr(EmitCx *cx, const HirExpr *e);
/* Like emit_expr, but appends the expression to `sec` (CW_DATA for a global
   initialiser).  On failure it writes the E600-slice trap expression into the
   same section, so a caller that closes the statement gets valid C. */
bool emit_expr_sec(EmitCx *cx, const HirExpr *e, CwSec sec);

/* B4: emits a string literal expression, spilling a non-printable/NUL-bearing
   literal to a sc_slit_<hash> byte array.  Exposed so a unit test can drive the
   collision path. */
const char *emit_str_lit(EmitCx *cx, const uint8_t *p, size_t n);
/* Test seam: restrict the literal-name hash to its low `bits` bits (1..63) so a
   test can force two distinct literals onto one base name; 0 restores 64. */
void emit_str_lit_hash_bits(unsigned bits);
bool emit_block(EmitCx *cx, const HirBlock *b);
bool emit_stmt(EmitCx *cx, const HirStmt *s);
/* The C expression of a loop step (`for (; cond; <step>)`), without indent or
   a trailing semicolon.  Handles the assignment and expression statements the
   parser allows in a step clause; false otherwise. */
bool emit_step(EmitCx *cx, const HirStmt *s);

/* Emits `{ ...; target = <tail>; }`.  The tail is evaluated exactly once and
   only here; emit_block evaluates it as an expression statement.  A value
   block is required to have a tail. */
bool emit_block_value(EmitCx *cx, const HirBlock *b, const char *target);

/* Value-position `if`/`match` (language.md §7.7, §8.4).  C has no expression
   form for a block, so the value is hoisted: this emits `T t_n;` at the
   current indent, fills it through emit_if/emit_match with that target, and
   returns the temp's C name for the caller to use.  NULL for any other
   expression (the caller keeps its existing path) or when the value cannot be
   lowered.  Only meaningful in a statement context (return, let, assign); a
   nested use inside an argument or an operand is still E600-slice. */
const char *emit_hoist_value(EmitCx *cx, const HirExpr *e);

/* n12: if/else.  e is HX_IF.  target NULL emits it as a statement; otherwise
   each branch's block is emitted through emit_block_value so exactly one
   assignment to target happens and an else-if chain nests. */
bool emit_if(EmitCx *cx, const HirExpr *e, const char *target);

/* n12: the statement forms the dispatcher (emit_stmt.c) delegates here:
   HS_IF, HS_WHILE, HS_FOR (both shapes), HS_BREAK, HS_CONTINUE and HS_LABEL. */
bool emit_flow_stmt(EmitCx *cx, const HirStmt *s);

/* n13: match.  target NULL emits it as a statement; otherwise every arm
   assigns target and the no-match path traps (the checker proved
   exhaustiveness). */
bool emit_match(EmitCx *cx, const HirExpr *e, const char *target);
/* n1c: the C text for HX_ARRAY/HX_TUPLE literals, HX_INDEX/HK_INDEX_BI
   reads and HK_FIELD_TUPLE access, or NULL for a construct this file does
   not claim.  An index read is an lvalue, so `a[i] = v` and compound
   assignment work through the statement path unchanged. */
const char *ex_index(EmitCx *cx, const HirExpr *e);

/* n1c: an aggregate literal as a declaration initialiser.  A leading
   HX_ARRAY becomes the brace form `{ ... }` (C cannot initialise an array
   from an array expression); HX_TUPLE likewise.  Returns false when e is not
   an aggregate this file claims. */
bool emit_agg_init(EmitCx *cx, const HirExpr *e, CwSec sec);


/* Emits an inline E600-slice comment followed by a runtime trap expression.
   The expression has type int and is not terminated; the caller supplies a
   semicolon in statement position. */
void emit_unsupported(Cw *w, const HirExpr *e, int kind);
void emit_unsupported_sec(Cw *w, const HirExpr *e, int kind, CwSec sec);

/* The C spelling of a def: l_ locals, p_ parameters, a mangled name for
   functions, g_ globals, d_ anything else.  Stable within one EmitCx. */
const char *emit_name(EmitCx *cx, const HirDef *d);

/* Emits `<tag>` definitions for every struct, union and enum reachable from the
   unit's items into CW_TYPES, in dependency order, and registers their layout
   assertions.  A by-value definition cycle is reported as a comment and returns
   false rather than emitting invalid C.  A no-op for units with no aggregates. */
bool emit_type_defs(EmitCx *cx, const HirUnit *u);

/* n1a: enum variant construction in expression position (HK_VARIANT, or an
   HX_DEF/HX_QUAL naming a DK_VARIANT).  Returns a compound literal with the
   numeric discriminant and, when present, the payload union member, matching
   emit_type.c's layout; NULL for any other expression. */
const char *ex_variant(EmitCx *cx, const HirExpr *e);

/* n1b: struct/union literals and struct-field access in expression position.
   Returns an arena-owned string, or NULL for a construct it does not claim.
   `v.f` for a value base and `p->f` for a pointer base; a literal is a
   compound literal with its fields in declaration order and omitted struct
   fields zero-initialised. */
const char *ex_struct(EmitCx *cx, const HirExpr *e);

/* The general expression-to-text entry point, so a specialised emitter can
   render a sub-expression (a field initialiser, a member base, an index key)
   instead of growing its own partial copy of the rules.  Returns NULL for a
   construct the slice does not lower. */
const char *emit_text(EmitCx *cx, const HirExpr *e);

/* Emits the whole unit: the banner and runtime includes, type definitions
   (via emit_type_defs), user prototypes, then every function definition and
   global in declaration order.  Returns false with an E600-slice comment in
   the generated C when a construct is unsupported; it never emits syntactically
   invalid C in that case.  `opts` may be NULL; when set, --no-line-directives
   turns the #line mapping off. */
bool emit_unit(Cw *w, Tc *tc, const HirUnit *u, const CliOpts *opts);

/* ---- M6c1 SIR emitter interfaces (c03; D1, D4, D5, D14) ----
   `Emit` is one unit's emitter state; defined by the M6c1 emitter.  The
   per-kind entry points emit into `e->cw` through the writer.  The native
   slice above keeps its own `EmitCx` interface. */

typedef struct Emit Emit;

void emit_printf(Emit *e, const char *fmt, ...);
const char *emit_type_name(Emit *e, Type *t);
void emit_drop(Emit *e, Type *t, const char *place);

const char *emit_fn_attrs(Emit *e, const HirDef *fn);
const char *emit_vec_type(Emit *e, const Type *t);

/* Rvalue emitters: evaluate `rv` and store the result into `dst`. */
bool emit_rv_arith(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_unop(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_cast(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_ref(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_aggr(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_slice(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_closure(Emit *e, const SirPlace *dst, const SirRvalue *rv);
bool emit_rv_other(Emit *e, const SirPlace *dst, const SirRvalue *rv);

/* Terminators. */
bool emit_term_goto(Emit *e, const SirTerm *t);
bool emit_term_switch(Emit *e, const SirTerm *t);
bool emit_term_call(Emit *e, const SirTerm *t);
bool emit_term_return(Emit *e, const SirTerm *t);
bool emit_term_trap(Emit *e, const SirTerm *t);

/* Call lowering by callee kind. */
bool emit_call_direct(Emit *e, const SirTerm *t);
bool emit_call_indirect(Emit *e, const SirTerm *t);
bool emit_call_foreign(Emit *e, const SirTerm *t);
bool emit_call_intrinsic(Emit *e, const SirTerm *t);

/* Statements. */
bool emit_stmt_assign(Emit *e, const SirStmt *s);
bool emit_stmt_drop(Emit *e, const SirStmt *s);
bool emit_stmt_storage(Emit *e, const SirStmt *s);
bool emit_stmt_noop(Emit *e, const SirStmt *s);

/* Lane-wise vector operations (Q202). */
bool emit_vec_op(Emit *e, const SirPlace *dst, const SirRvalue *rv);

#endif
