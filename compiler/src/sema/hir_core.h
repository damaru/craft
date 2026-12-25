#ifndef SC_SEMA_HIR_CORE_H
#define SC_SEMA_HIR_CORE_H

#include "base.h"
#include "diag.h"
#include "sema/types.h"
#include "sema/hir.h"

/* Core HIR kinds emitted by the typer, in the reserved range of the resolver's hir.h.
   They live in HirExpr.kind; the payload is an HirCore in HirExpr.ext. */
enum {
    HK_COERCE = HK_M3_BASE + 1,      /* co_kind, operand */
    HK_REQCALL,                      /* protocol operation; RQ_* */
    HK_BORROW_CORE,                  /* shared/exclusive borrow of a place */
    HK_DEREF_BI,                     /* built-in deref of ref/mut/own/gc/ptr */
    HK_INDEX_BI,                     /* built-in array/slice/str index */
    HK_VIEW,                         /* range view of a place */
    HK_TEMP,                         /* owner temporary, §7.5 scope */
    HK_FIELD_TUPLE,                  /* tuple field access, E307-free */
    HK_VARIANT,                      /* variant construction */
    HK_CLOSURE_CORE                  /* closure with its capture set */
};

/* HirExpr.flags2 bits owned by typeck; F2_NEEDS_GENERALISE and F2_SIG_FINISHED are on a function HirDef. */
enum { F2_USE_COPY = 1, F2_USE_MOVE = 2, F2_NEEDS_UNSAFE = 4, F2_NEEDS_GENERALISE = 8,
       F2_SIG_FINISHED = 16,
       /* On an HX_BLOCK built from an `unsafe {... }` (ST-borrowck): the block's own
          tokens are trusted, so the checker walks it with the safety context
          set (spec/language.md §12.1, Q58). It belongs to the block, not to
          whatever the surrounding walk happened to be doing. */
       F2_UNSAFE_BLOCK = 32,
       /* A private function whose Generics were synthesized from omitted
          parameter/return types (scheme.c). It stays on the scheme call
          path for Q100's plain-value check, while its now-filled HIR
          Generics make lowering monomorphise it like declared generics. */
       F2_INFERRED_SCHEME = 64,
       F2_STRUCT_DEFAULTS = 128 }; /* HX_STRUCTLIT written with trailing `..` */
enum { F2_USE_MASK = F2_USE_COPY | F2_USE_MOVE };

typedef enum UseMode { UM_NONE, UM_COPY, UM_MOVE } UseMode;

/* The closed coercion list of tc_coerce (D9). */
/* CO_DYN: a borrow or owned value coerced into a trait object (`&x` -> dyn_ref,
   `^x` -> dyn_mut, own(T) -> dyn_own; spec/generics.md §5), generics MD-2. */
typedef enum CoKind { CO_NONE, CO_ADD_CONST, CO_FN_LIT, CO_REBORROW, CO_NULL, CO_STR_FROM_C,
                      CO_DYN } CoKind;

/* HK_BORROW_CORE origin (Q81, Requirement 46). */
typedef enum BorrowOrigin {
    BO_USER, BO_RECV, BO_INDEX, BO_ARG_REBORROW, BO_DEREF_CALL
} BorrowOrigin;

/* HK_INDEX_BI base form. */
typedef enum IndexBase { IB_ARRAY, IB_SLICE, IB_STR, IB_PTR } IndexBase;

/* HK_TEMP owner-temporary scope of §7.5. */
typedef enum TempScope { TMP_STMT, TMP_COND, TMP_MATCH, TMP_FOR } TempScope;

/* HK_REQCALL flags. */
enum { RQ_SWAP = 1, RQ_NEGATE = 2, RQ_ORDER_AB = 4, RQ_USER_WRITTEN = 8,
       RQ_DYN = 16 /* dispatch through a trait object's vtable (generics.md §5) */ };

typedef struct HirCoreReqCall {
    const void *req;                 /* protocol declaration */
    Sym op;                          /* operation name */
    HirTys tyargs;
    HirExprs args;
    uint32_t flags;                  /* RQ_* */
} HirCoreReqCall;

typedef union HirCorePayload {
    struct { CoKind co_kind; HirExpr *operand; } coerce;
    HirCoreReqCall reqcall;
    struct { bool excl, temp; BorrowOrigin origin; } borrow;
    struct { TyKind kind; } deref;
    struct { IndexBase base; bool bounds_check; HirExpr *key; } index;
    struct { HirExpr *lo, *hi; bool inclusive, excl; } view;
    struct { TempScope scope; } temp;
    struct { uint32_t field; } field;
    struct { const void *decl; uint32_t variant; } variant;
    struct { TyKind kind; HirCapture *caps; uint32_t ncaps; } closure;
} HirCorePayload;

typedef struct HirCore { uint32_t kind; HirCorePayload u; } HirCore;

const HirCore *hir_core(const HirExpr *e);
HirCore *hir_core_mut(HirExpr *e);
UseMode hir_use_mode(const HirExpr *e);

HirExpr *hir_mk_match(Sema *s, Pos pos, HirExpr *scrut,
                      HirArm *arms, uint32_t narms, const Type *ty);
HirExpr *hir_mk_reqcall(Sema *s, Pos pos, const void *req, Sym op,
                        HirTys tyargs, HirExprs args, uint32_t flags);
HirExpr *hir_mk_coerce(Sema *s, Pos pos, CoKind kind, HirExpr *operand);
HirExpr *hir_mk_borrow(Sema *s, Pos pos, bool excl, HirExpr *place,
                       bool temp, BorrowOrigin origin);
HirExpr *hir_mk_local_fresh(Sema *s, Pos pos, HirDef *local, const Type *ty);
HirExpr *hir_mk_loop_break(Sema *s, Pos pos, HirDef *label, const Type *ty);

void hir_zonk(TyCtx *tc, struct HirUnit *u);
void hir_verify_core(struct HirUnit *u, const Diags *d);

#endif
