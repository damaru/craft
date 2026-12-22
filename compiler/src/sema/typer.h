#ifndef SC_SEMA_TYPER_H
#define SC_SEMA_TYPER_H

#include "diag.h"
#include "intern.h"
#include "sema/types.h"
#include "sema/layout_ops.h"

struct HirUnit; struct HirExpr; struct HirTy; struct Tc; struct Expect;
struct Sb; struct HirDef;
typedef enum SatResult { SAT_NOMATCH, SAT_MATCH, SAT_WHERE_FAILED, SAT_STUCK } SatResult;
typedef struct SatHost {
    void *self;                                  /* host-private data; NULL for the builtin host */
    /* The type context is a parameter, not `self`: a static host (sat_builtin_host) cannot bind a
       per-check TyCtx at start-up, and the level-0 answers (Copy, Zeroable, Integer) need one to
       look inside ADTs. Decision: explicit argument, so no caller convention is implied. */
    SatResult (*query)(void *self, TyCtx *tc, const void *req, const Type *const *args, uint32_t n,
                       const Type *const **out_args, const void **out_sat);   /* out_args: satisfaction's arguments, may bind variables */
    const void *(*op)(void *self, TyCtx *tc, const void *sat, Sym op_name);  /* fn item bound to the operation */
} SatHost;
extern const SatHost sat_builtin_host;     /* builtin_sat.c: Copy, Zeroable, Integer by structure */

typedef struct WellKnown {                 /* decl handles (HirItem*), filled by prelude_wk.c from the resolver's wk_get(Sema*, WkId) */
    const void *option, *result;
    const void *req_copy, *req_zeroable, *req_integer, *req_drop, *req_errfrom,
               *req_partial_eq, *req_partial_ord, *req_index, *req_index_ref, *req_index_mut, *req_index_set,
               *req_as_slice, *req_as_slice_mut, *req_as_str, *req_deref, *req_deref_mut,
               *req_iterator, *req_into_iter;
    Sym s_ok, s_err, s_some, s_none;
} WellKnown;

typedef struct CtHost { void *self; bool (*eval_u64)(void *self, const void *expr, uint64_t *out); } CtHost;


void tc_set_sat_host(struct Tc *tc, const SatHost *h);           /* generics */

/* Hooks generics installs (decision registration, no weak symbols). Defaults: check_item returns
   false (generic items are skipped), call, ctor_dyn and param_use report the internal E399. */
typedef enum ParamUse { PU_METHOD, PU_FIELD, PU_UNARY, PU_BINARY, PU_INDEX, PU_FOR, PU_DEREF } ParamUse;
typedef struct TcGenHooks {
    void *self;
    bool (*check_item)(void *self, struct Tc *tc, struct HirDef *it);                 /* true when handled */
    const Type *(*call)(void *self, struct Tc *tc, struct HirExpr *call, const struct Expect *ex);
    const Type *(*ctor_dyn)(void *self, struct Tc *tc, struct HirTy *t);
    /* generics request R1: an operator, method call, field access, index, `for` or deref whose operand type
       is TY_PARAM (or a borrow of one) is routed here; generics decides E512 vs E505 and returns the type. */
    const Type *(*param_use)(void *self, struct Tc *tc, struct HirExpr *e, ParamUse use, const Type *recv);
    /* generics D05: a call of a requirement operation written `R.op(args...)` whose receiver is not
       an abstract parameter (check_qual_op's param route did not take it), e.g.
       `Hash.hash(SipHash13, &k, ^h)` (spec/examples/map.craft). generics resolves the operation's own
       type parameters and checks the requirement through the satisfaction table. NULL: the type checker's
       ordinary error path. */
    const Type *(*req_op)(void *self, struct Tc *tc, struct HirExpr *call);
    /* MD-1: a method call `Type(args).m(vargs...)` through a type
       application: `call` is the rewritten qualified call, `head_ty` the
       elaborated applied type whose head parameters bind the method's. */
    const Type *(*type_app_call)(void *self, struct Tc *tc, struct HirExpr *call,
                                 const Type *head_ty, const struct Expect *ex);
    /* MD-1: a method referenced as a value through a type application
       (`Map(K, V).has`): the result is the method's signature with its head
       parameters substituted from `head_ty` (own parameters stay abstract). */
    const Type *(*type_app_value)(void *self, struct Tc *tc, struct HirExpr *mem,
                                  const Type *head_ty, const struct Expect *ex);
} TcGenHooks;
void tc_set_gen_hooks(struct Tc *tc, const TcGenHooks *h);

/* generics request R2: check one body with a generic environment. Tc.genv is an opaque pointer to the generics stage's
   Env (where-clauses, parameters); NULL for non-generic bodies. the generics stage's gen_check_item sets it and calls
   tc_check_fn_body once per generic item. */
void tc_check_fn_body(struct Tc *tc, struct HirDef *fn);
void tc_set_genv(struct Tc *tc, void *genv);
void *tc_genv(const struct Tc *tc);
/* generics request R5: SatHost.query may receive arguments with TF_HAS_PARAM; the host reads the
   where-environment through tc_genv. The level-0 hosts answer SAT_NOMATCH for such arguments. */

/* Extension table for HIR kinds added by other stages (conc scope/start/spawn/select, dyn list
   and map literals): kinds >= HK_EXT_BASE (0x200, defined in the resolver's hir.h). check_expr dispatches to
   the registered checker; an unregistered extension kind is the internal E399. */
typedef const Type *(*ExtCheck)(struct Tc *tc, struct HirExpr *e, const struct Expect *ex);
void tc_register_ext(uint32_t kind, ExtCheck f);
/* HX_OTHER (the resolver's node for AST forms sema does not lower itself, e.g. conc scope/select, dyn dyn
   literals): dispatched by the AST kind of e->ast; unregistered = E399. Used by conc and dyn. */
void tc_register_other(uint32_t ast_kind, ExtCheck f);
/* Constant-constructor predicate for top-level const initialisers (Q143, language.md §5.6);
   conc marks Atomic/Mutex constructors. Default: none beyond the type checker's own rules. */
void tc_set_const_ctor(struct Tc *tc, bool (*is_ctor)(const struct HirDef *callee));
/* Typed-dump printer for extension kinds; unregistered kinds print as `ext#N`. */
typedef void (*HirDumpFn)(struct Sb *out, const struct HirExpr *e);
void hir_dump_register_ext(uint32_t kind, HirDumpFn f);

/* DynHooks (dyn, dynamic files): called at the seven inference points where a Dyn operand or a
   Dyn expected type changes the rule. All NULL by default; dyn installs them with tc_set_dyn_hooks
   and never edits infer.c or the check_* files. Each returns NULL to fall back to the static rule. */
typedef struct DynHooks {
    void *self;
    const Type *(*binary)(void *self, struct Tc *, struct HirExpr *e, const Type *l, const Type *r);
    const Type *(*unary)(void *self, struct Tc *, struct HirExpr *e, const Type *x);
    const Type *(*call)(void *self, struct Tc *, struct HirExpr *e, const Type *callee);
    const Type *(*method)(void *self, struct Tc *, struct HirExpr *e, const Type *recv, Sym name);
    const Type *(*index)(void *self, struct Tc *, struct HirExpr *e, const Type *base, const Type *key,
                         int ctx);    /* ctx: 0 read, 1 assignment target (also nested `a[i][j] = v`) */
    const Type *(*field)(void *self, struct Tc *, struct HirExpr *e, const Type *base, Sym name);
    bool        (*coerce)(void *self, struct Tc *, struct HirExpr **e, const Type *have, const Type *want);  /* Dyn <-> T at an expected-type site */
    const Type *(*omitted)(void *self, struct Tc *, const struct HirDef *d);  /* rule 1: type of an omitted annotation in a dynamic unit (Dyn); NULL = static rule */
    struct HirExpr *(*truthy)(void *self, struct Tc *, struct HirExpr *cond);  /* rule 3: Dyn condition -> dyn_truthy */
} DynHooks;
void tc_set_dyn_hooks(struct Tc *tc, const DynHooks *h);

const LayoutTypeOps *tc_layout_ops(TyCtx *tc);   /* layout_ops.c: the adapter over Type and TyHost */

#endif
