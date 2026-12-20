#ifndef SC_SIR_SIRBUILD_H
#define SC_SIR_SIRBUILD_H

/* The HIR -> SIR builder (spec/borrow-checker.md §10.1, spec/language.md §7.5,
 * §8.2, §9.8).  One builder state `Bld` walks one typed HIR body and appends
 * statements and terminators to a `SirBody`.
 *
 * The split of the builder files, one owner each:
 *   build_core.c    a19  the primitives declared below (blocks, emit, term,
 *                       origin, local table, scope and loop lookup)
 *   build_expr.c    a35  the one dispatcher (`bld_expr`/`bld_stmt`/`bld_block`)
 *                       and the HIR extension table of `bld_register_ext`
 *   build_fn.c      a34  `sir_build_fn`
 *   build_scope.c   a20  scope stack, temp scopes, owners, defers, exits
 *   build_place.c   a21  places and access contexts
 *   build_operand.c a22  operands, constants, copy vs move, temps
 *   build_borrow.c  a23  `&e`/`^e` and the loan flavours
 *   build_call.c    a24  calls, intrinsics, two-phase activation
 *   build_assign.c  a25  assignment and compound assignment
 *   build_if.c      a26  `if`, short-circuit conditions
 *   build_loop.c    a27  `while`, C `for`, labels
 *   build_match.c   a28  match decision structure
 *   build_pat.c     a29  pattern bindings, destructuring, guards
 *   build_defer.c   a30  `defer` registration and per-exit copies
 *   build_ctrl.c    a31  `return`/`break`/`continue`/`?`, blocks and tails,
 *                        `trap`/`unreachable`, `unsafe`
 *   build_agg.c     a32  aggregates, casts, unary/binary, `sizeof`, `box`
 *   build_for.c     a33  built-in range and element `for`
 *   build_closure.c d10  closure literals and child bodies
 *   build_capture.c d11  capture (free-variable and mode) analysis
 *   build_goto.c    d13  labels and `goto` (`bld_goto_stmt`)
 *
 * Every builder other than build_core.c and build_expr.c is called only from
 * build_expr.c, except `bld_defer_copy` (called from `bld_exit`, build_scope.c)
 * and `sir_build_fn` (called from the check driver).
 *
 * Names reconciled against the M2/M3/M4 headers when this header was written
 * (the differences from the milestone text, so later waves do not trip):
 *   - `ty_is_copy`, `ty_is_zeroable`, `ty_needs_drop`, `ty_is_gc_carrying` are
 *     declared in "sema/traits.h", not in "sema/types.h"; `ty_fmt` is in
 *     types.h.  `ADF_GC_CARRYING` and `ADF_HELD` are in "sema/types.h".
 *   - `hir_core(e)`, `hir_use_mode(e)`, `HirCore`, `BorrowOrigin` (`BO_USER`,
 *     `BO_RECV`, `BO_INDEX`, `BO_ARG_REBORROW`, `BO_DEREF_CALL`),
 *     `RQ_USER_WRITTEN`, `TempScope` and the `HK_*` core kinds are in
 *     "sema/hir_core.h".
 *   - `hir_use_mode` returns `UseMode` (`UM_NONE`/`UM_COPY`/`UM_MOVE`); the
 *     flags `F2_USE_COPY`/`F2_USE_MOVE` live in `HirExpr.flags2`.
 *   - There is no dense HIR id: `HirId` (sir.h) is the M1 `Node.id` of the
 *     node's `const Node *ast` (`NodeId`, "syntax/ast.h"); synthetic M3 nodes
 *     built by `hir_mk_*` have `ast == NULL` and therefore id 0.  `SirOrigin`
 *     keeps `hexpr` because several synthetic nodes can share one NodeId.
 *   - `HirCapture` is `{ HirDef *var; int mode; Pos pos; }` with the modes
 *     `HCAP_DEFAULT`, `HCAP_COPY`, `HCAP_MOVE`, `HCAP_REF`, `HCAP_MUT`
 *     ("sema/hir.h"); the closure payload is
 *     `HirCorePayload.closure = { TyKind kind; HirCapture *caps; uint32_t ncaps; }`.
 *   - `RegionKind` in "sema/types.h" is `RG_STATIC`, `RG_ELIDED`, `RG_NAMED`,
 *     `RG_INFER`; `TyKind` also has `TY_VEC`, `TY_MASK`, `TY_VAR`, `TY_CONST`
 *     and `TY_ERR`.  `Type.shape` is the region-erased type.
 *   - `Map` ("base/map.h") is opaque (`map_new_ptr`, `map_get`, `map_put`);
 *     `VEC(T)` ("base/vec.h") has the fields `v`, `n`, `cap`; `Diags`
 *     ("base/diag.h") is opaque.
 *   - `struct CheckCx` is owned by "check/check.h" and only forward-declared
 *     here, so `sirbuild.h` includes no check header.
 *   - `bld_goto` is the GOTO terminator primitive of build_core.c (a19); the
 *     M5d `goto` statement builder is therefore `bld_goto_stmt`, since one
 *     name cannot be both.
 *
 * Signatures the milestone text left open (one builder each) are fixed here:
 * builders that lower a value take `(Bld *, const HirExpr *, SirPlace *dst)`
 * with `dst == NULL` for value discarded; statement-only builders take
 * `(Bld *, const HirStmt *)`; `bld_ctrl` takes one of `s`/`e` (exactly one
 * non-NULL) and `dst` for the value of an expression form; `bld_pat_bind`
 * takes the binding mode as a `BldAccess`; `bld_capture_analyze` writes an
 * arena-allocated `HirCapture` array. */

#include "base.h"
#include "arena.h"
#include "diag.h"
#include "map.h"
#include "vec.h"
#include "sema/hir.h"
#include "sir.h"
#include "tyview.h"

struct CheckCx;                                   /* check/check.h (a03) */

typedef enum { BS_BLOCK, BS_LOOP, BS_FN, BS_STMT_TEMP, BS_COND_TEMP, BS_MATCH_TEMP, BS_DEFER_COPY } BldScopeKind;
typedef enum { BX_FALL, BX_BREAK, BX_CONTINUE, BX_RETURN, BX_TRY, BX_GOTO } BldExitKind;
typedef enum { BA_VALUE, BA_SHARED, BA_EXCL } BldAccess;
typedef struct BldScope {
    uint8_t kind; HirId label; SirBlock brk, cont;          /* kind: BldScopeKind; brk/cont: BS_LOOP targets */
    VEC(SirLocal) owners; VEC(SirLocal) temps;              /* reverse order = drop order */
    VEC(const struct HirBlock *) defers; VEC(const struct HirExpr *) pre_exit;
    uint32_t first_local;
} BldScope;
typedef struct Bld {
    Arena *a; struct CheckCx *cx; SirBody *body; const TyView *tv; Diags *diags;
    const struct HirDef *fn;                                /* function whose body is being built */
    SirBlock cur;                                           /* SIR_NONE after a terminator: following code is unreachable */
    VEC(BldScope) scopes;
    Map *locals;                                            /* const HirDef * (DK_LOCAL/DK_PARAM) -> SirLocal */
    Map *labels;                                            /* label HirId -> scope depth (goto: M5d) */
    uint32_t next_defer_copy;
    uint8_t exit_edge;                                      /* exit-edge kind while lowering a defer copy (0 outside) */
} Bld;
typedef void (*BldExtFn)(Bld*, const struct HirExpr*, SirPlace *dst);   /* dst NULL: value discarded */

/* build_core.c (a19): primitives */
SirBlock  bld_new_block(Bld*);
void      bld_set_cur(Bld*, SirBlock);
void      bld_emit(Bld*, SirStmt);                 /* appends to cur; no-op when cur == SIR_NONE */
void      bld_term(Bld*, SirTerm);                 /* sets cur's terminator, cur = SIR_NONE */
void      bld_goto(Bld*, SirBlock);
void      bld_switch(Bld*, SirOperand discr, const SirCase*, uint32_t n, SirBlock otherwise, uint8_t origin_kind,
                     HirId cond, HirId cond_whole, uint32_t loop);
SirOrigin bld_origin(Bld*, const struct HirExpr*);  /* pos, NodeId, hexpr, current defer copy */
SirLocal  bld_local_of(Bld*, const struct HirDef*);   /* creates on first use */
BldScope *bld_scope_top(Bld*);
BldScope *bld_loop_find(Bld*, HirId label);          /* innermost loop if label == SIR_NONE */

/* build_expr.c (a35): dispatch over M2 HX_* / HS_* and M3 core kinds; extension table */
void      bld_expr(Bld*, const struct HirExpr*, SirPlace *dst);
void      bld_stmt(Bld*, const struct HirStmt*);
void      bld_block(Bld*, const struct HirBlock*, SirPlace *dst);
void      bld_register_ext(uint32_t hir_kind, BldExtFn);   /* HK_EXT_BASE.. (M9, M10); explicit, called at session init */

/* build_fn.c (a34) */
SirBody  *sir_build_fn(struct CheckCx *cx, const struct HirDef *fn);

/* build_scope.c (a20) */
void      bld_scope_push(Bld*, BldScopeKind, HirId label);
void      bld_scope_pop(Bld*);                             /* emits the fall-through exit sequence */
SirLocal  bld_temp(Bld*, SirTy, const struct HirExpr *at);
void      bld_reg_owner(Bld*, SirLocal);
void      bld_local_live(Bld*, SirLocal);                 /* sync: emit StorageLive at the declaration point */
void      bld_reg_defer(Bld*, const struct HirBlock *body, HirId id);
void      bld_exit(Bld*, uint32_t to_depth, BldExitKind);  /* exit sequence for every scope left */
void      bld_scope_pre_exit(Bld*, const struct HirExpr *call);   /* M9 scope barrier: runs before the scope's defers and drops */

/* build_place.c (a21) */
SirPlace   bld_place(Bld*, const struct HirExpr*, BldAccess);
/* build_operand.c (a22) */
SirOperand bld_operand(Bld*, const struct HirExpr*);
void       bld_expr_into(Bld*, const struct HirExpr*, SirPlace dst);
/* build_borrow.c (a23) */
SirOperand bld_borrow(Bld*, const struct HirExpr *borrow);   /* M3 HK_BORROW_CORE.origin -> loan flavour, two-phase */
/* build_call.c (a24) */
void       bld_call(Bld*, const struct HirExpr *call, SirPlace dest);   /* intrinsics through intrin_by_name */
/* build_assign.c (a25) */
void       bld_assign(Bld*, const struct HirStmt*);

/* build_if.c build_loop.c build_match.c build_pat.c build_defer.c build_ctrl.c build_agg.c build_for.c:
   one entry each, called only from build_expr.c (plus bld_defer_copy from bld_exit) */
void       bld_if(Bld*, const struct HirExpr *e, SirPlace *dst);     /* HX_IF; dst NULL: statement position */
void       bld_loop(Bld*, const struct HirStmt *s);                   /* HS_WHILE, HS_FOR (C form), HS_LABEL */
void       bld_match(Bld*, const struct HirExpr *e, SirPlace *dst);   /* HX_MATCH */
void       bld_pat_bind(Bld*, const struct HirPat *pat, SirPlace scrut, BldAccess mode);
void       bld_defer(Bld*, const struct HirStmt *s);                  /* HS_DEFER: DEFER_ARM and registration */
void       bld_defer_copy(Bld*, const struct HirBlock *body, uint32_t copy);   /* one lowered copy per exit edge */
void       bld_ctrl(Bld*, const struct HirStmt *s, const struct HirExpr *e, SirPlace *dst);
void       bld_agg(Bld*, const struct HirExpr *e, SirPlace *dst);
bool       bld_is_len_member(const Bld*, const struct HirExpr *e);   /* `.len` builtin on array/slice/str */
void       bld_for(Bld*, const struct HirStmt *s);

/* M5d: build_closure.c build_capture.c build_goto.c */
void       bld_closure(Bld*, const struct HirExpr *e, SirPlace *dst);   /* HX_CLOSURE / HK_CLOSURE_CORE */
void       bld_capture_analyze(Bld*, const struct HirExpr *closure, HirCapture **out, uint32_t *n);
void       bld_goto_stmt(Bld*, const struct HirStmt *s);                /* HS_GOTO, HS_LABEL */

#endif
