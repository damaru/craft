#ifndef SC_CT_CT_H
#define SC_CT_CT_H

#include "base.h"
#include "sema/hir.h"
#include "sema/layout_ops.h"
#include "value.h"
typedef struct CtCtx CtCtx;
typedef struct CtCall CtCall;
typedef struct CtArg CtArg;
typedef struct Expansion { int pos_kind; int speculative;
                           const Node *call; HirDef *fn;
                           HirScope *scope; uint32_t seq; HirUnit *unit; HirExpr *out_expr; HirTy *out_ty;
                           HirStmts out_stmts; HirDefs out_items;
                           const Node *target;       /* item attribute target, passed as final syntax arg */
                           const Node *out_node;     /* AST result when want_ast is set */
                           uint8_t want_ast; } Expansion;
typedef struct CtIntrinsic { const char *unit, *name; int (*fn)(CtCtx *, const CtCall *, struct CtVal *out); } CtIntrinsic;

void ct_install(Sema *);
int  ct_eval_expr(CtCtx *, const HirExpr *, struct CtVal *out);
int  ct_eval_bool(CtCtx *, const HirExpr *, Pos at, bool *out);
int  ct_call_fn(CtCtx *, HirDef *fn, const CtArg *args, uint32_t n, Pos call, struct CtVal *out);
const CtIntrinsic *ct_intrinsic(const char *unit, const char *name);
/* The registry key of a unit is derived from the unit's real path, not from
   the search root it was found through: a unit under the toolchain std
   directory is `std/<basename>` however it was spelled (`std/meta.craft`,
   `../../std/meta.craft`, or `-I <std-dir>` plus `meta.craft`), a prelude unit is
   the "" key the builtins use. ct_intrinsic_any matches NAME under any unit
   and is only a filter; ct_intrinsic_for is the dispatch lookup. */
const CtIntrinsic *ct_intrinsic_any(const char *name);
const CtIntrinsic *ct_intrinsic_for(const HirUnit *, const char *name);

typedef int (*CtIntrinsicFn)(CtCtx *, const CtCall *, struct CtVal *out);
int  ct_register_intrinsic(const char *unit, const char *name, CtIntrinsicFn);
int  ct_eval_u64(Sema *, const HirExpr *, uint64_t *out);
/* Evaluate a compile-time scalar (CV_INT or CV_BOOL) to its unsigned bit
   pattern, for constant initializers such as Atomic.new(c). */
int  ct_eval_const_scalar(Sema *, const HirExpr *, uint64_t *out);
bool ct_is_atomic_new_init(const HirExpr *e);
bool ct_is_conc_const_ctor_init(const HirExpr *e);
int  ct_eval_const_value(Sema *s, const HirExpr *e, const struct CtVal **out);
void ct_stats(uint64_t *steps, uint32_t *consts);
int  ct_eval_const(Sema *, HirDef *cnst, const struct CtVal **out);
int  ct_call(Sema *, const HirDef *fn, const struct CtVal *args, uint32_t n, Pos at, struct CtVal *out);
int  ct_splice_source(Sema *, const char *text, int cat, Pos at, struct CtVal *out);
Sym  ct_gensym(Sema *, const char *hint);
int  ct_fold_float(Sema *, const HirExpr *, int bits, uint64_t *ieee_bits_out);
/* sema e09: the layout view of the HIR. hir_layout_ops adapts HirTy to the type checker's
   LayoutTypeOps so the lowering stage's layout_type lays it out; the three queries use the
   target's LayoutModel and append a Q146 layout-check record to u (when u is
   not NULL). Each returns 0 on success; an abstract type (a type parameter)
   is E609, an offset_of of a non-field is E607. */
const LayoutTypeOps *hir_layout_ops(Sema *);
int  hir_sizeof(Sema *, HirUnit *u, Pos at, const HirTy *, uint64_t *out);
int  hir_alignof(Sema *, HirUnit *u, Pos at, const HirTy *, uint64_t *out);
int  hir_offset_of(Sema *, HirUnit *u, Pos at, const HirTy *, Sym field, uint64_t *out);
/* Expansion: evaluates a `when` condition and returns the taken branch
 * node (an AST block, or a nested when), or NULL when nothing is taken. */
const struct Node *ct_when_branch(Sema *, struct HirUnit *, struct HirScope *, uint32_t seq,
                                  const struct Node *when);
/* sema e16: materialise a compile-time value as checked HIR; see
   ct_materialise.h for the status codes. */
int  ct_materialise(Sema *, const CtVal *, HirScope *, Expansion *);
int  enum_discs(Sema *, struct HirDef *);

#endif
