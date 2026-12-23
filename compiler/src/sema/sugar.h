#ifndef SC_SEMA_SUGAR_H
#define SC_SEMA_SUGAR_H

#include "base.h"
#include "base/codes.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "sema/hir.h"

/* Internal typeck interface: method receivers, Q155 auto-deref, indexing,
   comparison, `?`, `or`, `for` and the level-0 implementation host. sema leaves
   these forms in the tree; the checkers in D02-D13 rewrite them to the core
   nodes of sema/hir_core.h. No function here has a body yet: D01 fixes the
   seam so the parallel typeck tasks can be written against one header. */

/* ---- Receiver adjustment (language.md §6.7, Requirement 30, D04) ---- */

/* The form of the receiver expression. The const/value split is kept because
   a `self: mut(T)` call accepts only a `var` place. The dyn_* forms are the
   trait-object counterparts of ref/mut/own; Requirement 30 singles out
   dyn_ref as the E003 case for `self: mut`. */
typedef enum RecvForm {
    RF_CONST_VALUE,                 /* const T */
    RF_VAR_VALUE,                   /* var T */
    RF_CONST_OWN,                   /* const own(T) */
    RF_VAR_OWN,                     /* var own(T) */
    RF_REF,                         /* ref(_, T) */
    RF_MUT,                         /* mut(_, T) */
    RF_GC,                          /* gc(T) */
    RF_DYN_REF,                     /* dyn_ref(...) */
    RF_DYN_MUT,                     /* dyn_mut(...) */
    RF_DYN_OWN,                     /* dyn_own(...) */
    RF_COUNT
} RecvForm;

/* The declared self mode: the type of the method's first parameter. */
typedef enum SelfMode { SM_VALUE, SM_REF, SM_MUT, SM_OWN, SM_COUNT } SelfMode;

/* One step of a receiver adjustment. ADJ_BYVAL is the §6.7 "copy if Copy,
   otherwise move" rule; recv_adjust resolves it to ADJ_COPY or ADJ_MOVE once
   the receiver's type is known. ADJ_DEREF_REF/ADJ_DEREF_MUT are the
   deref-borrows `&*c` and `^*c` of an `own`/`gc` receiver.

   The autoderef resolution order (autoderef.c) records its own steps in the
   same list, so it can say which transition it took: ADJ_DEREF is a built-in
   wrapper deref (ref/mut/own/gc/ptr), ADJ_VIEW is an array seen as a slice,
   and ADJ_USER_DEREF is a user `Deref(T, U)` call. The §6.7 receiver table
   never produces ADJ_VIEW or ADJ_USER_DEREF. The new values are appended so
   every existing step keeps its numeric value. */
typedef enum AdjStep {
    ADJ_NONE,                       /* explicit no-op */
    ADJ_COPY,                       /* copy the value */
    ADJ_MOVE,                       /* move the value */
    ADJ_BYVAL,                      /* copy when Copy, else move */
    ADJ_REF,                        /* shared borrow */
    ADJ_MUT,                        /* exclusive borrow */
    ADJ_DEREF,                      /* plain built-in deref */
    ADJ_DEREF_REF,                  /* §7.2 deref-borrow &*c */
    ADJ_DEREF_MUT,                  /* §7.2 deref-borrow ^*c */
    ADJ_VIEW,                       /* array viewed as a slice */
    ADJ_USER_DEREF                  /* user Deref(T, U) call */
} AdjStep;

/* The adjustment list applied to the receiver, in order. An empty list is
   the no-op adjustment (ADJ_NONE is available for table rows that spell it
   out). Every §6.7 cell needs at most a short fixed sequence, hence the
   fixed bound rather than a VEC. */
enum { ADJ_MAX = 4 };
typedef struct Adj {
    uint8_t n;
    AdjStep step[ADJ_MAX];
} Adj;

/* Who reports a disallowed receiver cell. E300 covers the cells §6.7 does
   not list; E003 is the type checker's, while E002 (move out of a borrow) and E001 (gc by
   value of a non-Copy type) are the borrow checker's. */
typedef enum Milestone { MS_NONE, MS_M3, MS_M5 } Milestone;

/* One cell of the §6.7 receiver table. A cell is allowed when err == 0;
   otherwise it is the diagnostic err_ms reports. `err_unless_copy` marks the
   type-dependent cells (`self: T` with a borrow/gc receiver): the adjustment
   is ADJ_COPY and the error applies only when the pointee is not Copy. */
typedef struct RecvRow {
    RecvForm form;
    SelfMode mode;
    Adj adj;
    unsigned err;                   /* an E_* code, or 0 for an allowed cell */
    Milestone err_ms;               /* MS_NONE when err == 0 */
    bool err_unless_copy;
} RecvRow;

/* D04 adjust.c: the table, terminated by a row with form RF_COUNT. */
extern const RecvRow recv_table[];
const RecvRow *recv_row(RecvForm form, SelfMode mode);

/* D04 adjust.c: classify a typed receiver expression and a method's declared
   mode, then apply the §6.7 adjustment to e (changing it to the borrow, move,
   copy or deref calls the row names) and return the adjusted receiver type.
   A cell whose err_ms is MS_M5 is not an typeck diagnostic: no error is emitted,
   the receiver is typed as the call expects it, and *m5 (when non-NULL) is
   set so the caller can mark the node for borrowck. */
RecvForm recv_form(Tc *tc, const HirExpr *e, const Type *ty);
SelfMode self_mode_of(const HirDef *method);
const Type *recv_adjust(Tc *tc, HirExpr *e, const Type *recv, SelfMode mode,
                        const Expect *ex, bool *m5);

/* ---- Q155 auto-deref (D02 autoderef.c) ---- */

/* Result of the one resolution order of Q155: the operand's own type first,
   then at most one Deref(T, U) step through the implementation host, then the
   built-in steps through ref/mut/own/gc. `user` records that the single user
   Deref step was taken, so no caller can chain a second one. */
typedef struct AutoDeref {
    const Type *ty;                 /* resolved type */
    Adj adj;                        /* steps from the operand type to ty */
    bool user;                      /* the Deref(T, U) step was used */
} AutoDeref;

/* D02 autoderef.c */
AutoDeref autoderef(Tc *tc, const Type *t, PlaceCx cx, Pos at);
/* The target U when t implements Deref(T, U); used by the method, field,
   index, comparison and `for` resolution orders. */
bool autoderef_deref(Tc *tc, const Type *t, const Type **out);

/* ---- Deref/DerefMut (Q155, D03 deref_adj.c) ---- */

/* `&g`/`^g` on a Deref type is a deref/deref_mut call; `*g` is the place
   through that call. These builders create the HK_REQCALL nodes; the
   deref_adjust checker is the TC_SLOT_DEREF_ADJUST row that borrow.c calls
   for a HX_BORROW or HX_DEREF whose operand implements Deref. */
HirExpr *deref_borrow_call(Tc *tc, HirExpr *place, bool excl, Pos at);
HirExpr *deref_place_call(Tc *tc, HirExpr *place, Pos at);
const Type *deref_adjust(Tc *tc, HirExpr *e, const Expect *ex);

/* ---- Method calls (D05 method.c) ---- */

/* Look `name` up as a method of the receiver's type, through type aliases
   and the `gc`/`str` constructors (Q166, Q175); vec/mask receivers go through
   vec_method_lookup (tc.h). Returns NULL when there is no such method. */
HirDef *method_lookup(Tc *tc, const Type *recv, Sym name, Pos at);
/* The rewrite of a call whose callee is HX_MEMBER: field-before-method Q128,
   receiver adjustment, argument coercion and the qualified-call result. */
const Type *check_method_call(Tc *tc, HirExpr *e, const Expect *ex);

/* ---- Indexing (D06 index.c, D07 index_set.c, D08 range_idx.c) ---- */

/* `x[k]` in value/shared/exclusive context. assign_target is set for the
   whole target of `x[k] = e`, including nested targets (`a[i][j] = e`); it
   selects IndexSet and stops a copy fallback from being used for a write. */
const Type *index_check(Tc *tc, HirExpr *e, const Expect *ex, bool assign_target);
/* The HX_INDEX row over index_check(..., false). */
const Type *check_index(Tc *tc, HirExpr *e, const Expect *ex);
/* `x[k] = e` and `x[k] op= e` (D07). */
const Type *index_assign(Tc *tc, HirStmt *st, const Expect *ex);
const Type *index_compound(Tc *tc, HirStmt *st, const Expect *ex);
/* `a[lo..hi]` and `^a[lo..hi]` with the Q139 base rule, AsSlice/AsSliceMut/
   AsStr and E306 (D08). */
const Type *check_range_index(Tc *tc, HirExpr *e, const Expect *ex);

/* ---- Comparisons, `?`, `or` (D09-D11) ---- */

/* Non-primitive comparisons: Q140 evaluation order, swap/negate, temporaries
   and the HK_REQCALL form (D09 cmp.c). */
const Type *check_compare(Tc *tc, HirExpr *e, const Expect *ex);
/* `a + b`, `a - b`,... on an operand that is still a scheme variable of a
   private inferred function: the Q140 rewrite to `Add.add(&a, &b)` etc., so
   scheme.c infers the `Add(T)` predicate from the protocol call
   (type-inference.md §5 #5). Returns NULL when the operator is not
   one of `+ - * / %` or the prelude protocol is missing. */
const Type *req_binop_call(Tc *tc, HirExpr *e, const Type *t);
/* Rewrite a binary operator on an abstract type parameter into its
   protocol operation call (`PartialEq.equals`, `PartialOrd.lt`,
   `Add.add`,...) so lowering dispatches through the concrete implementation
   after monomorphisation instead of emitting a raw C operator. `flags`
   carries RQ_SWAP/RQ_ORDER_AB; NEGATE adds RQ_NEGATE. */
const Type *req_binop_rewrite(Tc *tc, HirExpr *e, const void *req,
                              const char *opname, const Type *t,
                              const Type *result, uint32_t flags, bool negate);
/* `?` on Option and Result, Q126 conversion and the Q169 compare first
   (D10 sugar_try.c). */
const Type *check_try(Tc *tc, HirExpr *e, const Expect *ex);
/* `or` and `or else` (D11 sugar_or.c). */
const Type *check_or(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_or_else(Tc *tc, HirExpr *e, const Expect *ex);

/* ---- `for` (D12 sugar_for.c) ---- */

/* The iterator rewrite and the Q185 three-valued query: "implements Iterator"
   falls through to IntoIter on SAT_NOMATCH and SAT_WHERE_FAILED; SAT_STUCK is
   returned unchanged. The built-in range/array/slice/str forms are handled
   before the query. */
const Type *check_for_iter(Tc *tc, HirStmt *st, const Expect *ex);
SatResult for_iter_query(Tc *tc, const Type *ty, const Type *const **out_args,
                         const void **out_sat);

/* ---- Level-0 implementations (D13 sat_simple.c) ---- */

/* The host over non-generic implement items, with the builtin Copy/Zeroable/
   Integer answers as its fallback (decision D4). `sat_simple_install` is
   called from the typeck plugin's install; generics later replaces it through
   tc_set_sat_host. */
const SatHost *sat_simple_host(Tc *tc);
void sat_simple_install(Tc *tc);

/* ---- Additions to the tc.h seam ----
   tc.h has no shared place query and exposes only the raw SatHost pointer.
   These are declared here, and in these owners, because D01 may not edit
   tc.h; each is a thin wrapper over data already in Tc. */
bool tc_is_place(const HirExpr *e);             /* D02 autoderef.c */
bool tc_place_mutable(const HirExpr *e);        /* D02 autoderef.c */
SatResult tc_sat_query(Tc *tc, const void *req, const Type *const *args,
                       uint32_t n, const Type *const **out_args,
                       const void **out_sat);   /* D13 sat_simple.c */
const HirDef *tc_sat_op(Tc *tc, const void *sat, Sym op);  /* D13 sat_simple.c */

#endif
