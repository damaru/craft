#ifndef SC_SEMA_GENERICS_H
#define SC_SEMA_GENERICS_H

/* generics A01: the requirement core's context, parameters, environment and
   instantiation table. generics does not include HIR headers: everything it needs
   from sema arrives through GenHost (six callbacks), and unit tests fake it with
   tests/unit/gfix.h.

   generics reconciled. `Decl` and `Unit` (tyops.h) are opaque `const void *`
   so that the generics library (coherence, dispatch, orphan, sattab, env,
   req_builtin, sat_host) stays HIR-free. In the compiler a `Decl` is the resolver's
   `HirDef *` (the `HirItem` alias) and a `Unit` is `HirUnit *` -- the same
   handles `Type.decl` and the type checker's `SatHost` carry. `sema/gen_hir.h` is the one
   place that names that mapping and reads the resolver's HIR payloads
   (`HirGenerics`, `as.req`, `as.sat`, `as.law`); `gen_stage.c` is the one
   place that builds a `GenCtx` for a session and supplies the `GenHost` over
   the merged sema/typeck headers. */

#include <stdio.h>

#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "sema/types.h"
#include "sema/typer.h"
#include "sema/tyops.h"
#include "sema/infer.h"
/* generics reconciliation: the parser's syntax/ast.h already defines GParamKind with
   the same three enumerators (GP_TYPE/GP_LIFETIME/GP_CONST, GP_TYPE = 1; it is
   the NK_GPARAM auxiliary). the generics stage's own typedef of that name clashed as soon as
   a translation unit included sema.h and reqs.h together, so generics shares the parser's
   type -- and a collect pass copies a parameter's `aux` straight into
   `GParam.kind` without a translation table. */
#include "syntax/ast.h"

typedef uint32_t ReqId;                       /* 0 = none */
typedef uint32_t SatId;

typedef struct GParam {
    Sym name; GParamKind kind;                /* GParamKind: syntax/ast.h */
    const Type *cty;                          /* GP_CONST: integer, bool or char type */
    const uint32_t *outlives; uint32_t nout;  /* GP_LIFETIME: indices of the lifetimes it must outlive */
    bool is_out;                              /* requirement `out` parameter: determined by the input tuple (rules.md H.2) */
} GParam;
typedef struct Pred { ReqId req; const Type **args; uint32_t nargs; Pos at; } Pred;
typedef struct Generics {
    Decl owner;
    GParam *params; uint32_t nparams;
    uint32_t nhead;                           /* methods: leading params declared on the type head */
    Pred *where; uint32_t nwhere;
} Generics;

typedef enum { DC_ADT, DC_ALIAS, DC_FN, DC_REQ, DC_SAT, DC_OTHER } DefClass;

/* What generics needs beyond the type checker's TyHost; unit tests fake it with tests/unit/gfix.h
   and gen_stage.c supplies the one over the merged sema HIR (a `Decl` is
   `const HirDef *`, a `Unit` is `const HirUnit *`; see sema/gen_hir.h).
   generics reconciliation against the merged headers:
     - `wk` takes a PreludeReq value, but the resolver's `WkId` (prelude.h) does not name
       every PreludeReq (Add Sub Mul Div Rem IndexRef IndexSet AsSliceMut AsStr
       have no WkId), so the host resolves `req_known_name(k)` in
       `prelude_scope`, the same table `wk_get` reads (genh_prelude_decl).
     - `unit_imports` is transitive, while modules.h's `unit_imports` is the
       direct edge only; gen_hir.h's genh_unit_imports takes the closure.
     - `unit_is_prelude` maps to `unit_is_compiler_provided` (all prelude/ units
       are marked `provided` by prelude_load). */
typedef struct GenHost {
    void *ud;
    Unit     (*decl_unit)(void *ud, Decl d);                                  /* HirDef.unit */
    DefClass (*decl_class)(void *ud, Decl d);                                 /* genh_def_class */
    Sym      (*decl_name)(void *ud, Decl d);                                  /* HirDef.name */
    bool     (*unit_is_prelude)(void *ud, Unit u);                            /* unit_is_compiler_provided */
    bool     (*unit_imports)(void *ud, Unit from, Unit to);                   /* transitive */
    Decl     (*wk)(void *ud, uint32_t prelude_req);                           /* a PreludeReq: declaration of a prelude name, NULL if absent */
    /* A14/A17: the printable name of a unit ("std/vec", "user.craft"), for the
       E506/E507 notes that name where a satisfaction was written. NULL keeps
       diag_req.c's fallback, which describes a place by the declaration that
       defines it (correct, only less direct). */
    Sym      (*unit_name)(void *ud, Unit u);
} GenHost;

typedef struct GenHooks {                     /* default installed by gen_new: permissive */
    void *ud;
    bool (*send_sync)(void *ud, const Type *t, uint32_t prelude_req);   /* borrowck installs the structural table; prelude_req is a PreludeReq (reqs.h: PR_SEND/PR_SYNC) */
} GenHooks;

/* own(T) -> dyn_own(R + a): lifetimes of T must outlive a. Recorded per definition for borrowck (Requirement 25). */
typedef struct DynOutlives { const void *expr; const Type *payload; const Region *bound; Pos at; } DynOutlives;

typedef struct ReqReg ReqReg;
typedef struct SatTable SatTable;
typedef struct InstTable InstTable;
typedef struct WfQueue WfQueue;
typedef struct SatPairTable SatPairTable;

struct Env;
typedef struct GenCtx {
    Arena *ar; TyCtx *tc; Interner *in; Diags *dg;
    GenHost host; GenHooks hooks;
    ReqReg *reqs; SatTable *sats; InstTable *insts; WfQueue *wfq;
    SatPairTable *satpairs;                    /* the pairs sat_check recorded for borrowck (`sat_pairs`) */
    struct Tc *tcx;                           /* the type checker's checker state, set by gen_hooks.c; NULL in unit tests */
    /* The environment of the definition being checked now (A16): set by
       gen_check_item around a generic body, read by req_builtin's ParamOracle,
       which typeck calls without an Env argument. NULL outside a generic body. */
    const struct Env *curenv;
    /* the units whose tables gen_prepare_unit already collected, so a
       session that checks several user modules collects each unit once. */
    Unit *prepared_units; uint32_t nprepared, capprepared;
    uint32_t resolved_typeof;                 /* prefix of prepared_units already typeof-resolved */
    /* the per-definition `dyn_own(R + a)` obligations `dyn_coerce`
       records and `gen_dyn_obligations` returns for borrowck (dynobj_coerce.c owns
       the layout). */
    struct DynObligTable *dynob;
} GenCtx;

GenCtx *gen_new(Arena *ar, TyCtx *tc, Interner *in, Diags *dg, const GenHost *host);
/* Releases the tables' hash maps (their nodes live in the arena). Unit tests
   call it from their fixture teardown so the suite is leak-clean. */
void gen_free(GenCtx *g);
struct Sema;
/* Defined in gen_stage.c: the `generics` SemaPlugin creates the session's
   GenCtx at install and keeps it in a small per-Sema table; gen_ctx returns
   it (NULL before install or for another session). gen_set_hooks is the borrow checker's
   entry: it replaces the permissive default `send_sync` answer. */
GenCtx *gen_ctx(struct Sema *s);                                             /* the session's GenCtx, created by the generics stage's `generics` plugin at session init */
void gen_set_hooks(GenCtx *g, const GenHooks *h);                            /* borrowck calls it from its plugin install */
uint32_t gen_dyn_obligations(const GenCtx *g, Decl fn, const DynOutlives **out);   /* region constraints of coercions in fn */
char *gen_fmt_pred(GenCtx *g, const Pred *p);                                /* "Ord(Vec(i32))" */

/* gen_hooks.c fills the type checker's TcGenHooks (typer.h: check_item, call,
   param_use, ctor_dyn) and installs them with tc_set_gen_hooks; gen_stage.c
   calls it from gen_install and then sat_host_install. Returns false without
   touching anything when the GenCtx has no Tc (a plugin installed too early)
   or when nothing has been collected yet (req_count/sattab_count/inst_count
   all 0): the generics stage's SatHost answers from the requirement tables, so installing it
   before collection turns every `satisfy` of the unit into an E505. 's
   driver calls it again after it has collected the unit's tables. Idempotent. */
bool gen_hooks_install(GenCtx *g);

/* ---- generics scheme.c (private functions with omitted types) ---- */

/* One scheme variable of a private function with omitted types and the name
   its generalised parameter takes (`name` 0 lets scheme_generalise synthesize
   T0, T1,...). The same struct and the same generalisation entry exist in
   's solve_req.c on the unmerged m4b-solve branch: on merge keep this
   file's definition of scheme_generalise and drop solve_req.c's copy. */
typedef struct SchemeVar { const Type *var; Sym name; } SchemeVar;
/* Generalise the scheme variables `vars[0..nvars)` of the private function
   `fn` into a `Generics`: one leading `T: type` parameter per variable (in
   order) and `reqs` as the inferred `where`. Each variable is bound to its
   new TY_PARAM (owner `fn`, index i), so a following ty_zonk rewrites the
   signature and the body; returns NULL when there is nothing to generalise. */
Generics *scheme_generalise(GenCtx *g, Decl fn, SchemeVar *vars, uint32_t nvars,
                            const Pred *reqs, uint32_t nreqs);
/* True when the body of `fn` calls or names `fn` itself: a recursive inferred
   function stays monomorphic (type-inference.md §5). */
bool scheme_recursive(GenCtx *g, Decl fn);
/* The generalised scheme of the private function `fn`: on first use it
   generalises the function (its still-free scheme variables become leading
   `T: type` parameters, the requirement calls of its typed body that mention
   one become the inferred `where`) and records the result with gen_def.
   Returns NULL when there is nothing to generalise (not an inferred private
   function, recursive, or no free scheme variable left). Never reports. */
Generics *scheme_of_fn(GenCtx *g, struct Tc *tc, struct HirDef *fn);
/* Definition-time entry for 's driver: generalise `fn` or report E311 for
   a field/method access left stuck on an unconstrained scheme variable, or
   for a recursive function that still has an unconstrained type ("write an
   explicit return type"). Returns the errors added. */
uint32_t scheme_check_fn(GenCtx *g, struct Tc *tc, struct HirDef *fn);
/* The call half (Q99): substitute the instantiation `sb` into each inferred
   `where` predicate of `gen` and resolve it once its arguments are concrete;
   E505 through diag_unsat with `why` as the note. Returns errors added. */
uint32_t scheme_check_preds(GenCtx *g, struct Tc *tc, const Generics *gen, const Subst *sb,
                            Pos at, const char *why);

/* Assumption environment of one definition. */
struct Env {
    const Generics *gen;
    Pred *facts; uint32_t nfacts;             /* where + prerequisite closure + implied bounds, regions erased */
    Decl self_adt;                            /* the type whose own method/satisfaction this is, NULL if none */
};
typedef struct Env Env;
Env *env_new(GenCtx *g, const Generics *gen);                                /* where + closure */
void env_add_implied(GenCtx *g, Env *e, const Type *adt_app);                /* Q156: the where of S(params), substituted */
void env_add_implied_type(GenCtx *g, Env *e, const Type *t);                 /* Q156: every S(args...) in t, recursively */
void env_add(GenCtx *g, Env *e, const Pred *p);                              /* adds p and its prerequisite closure */
bool env_has(const GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n);
/* The environment the type checker's ParamOracle answers from while a generic body is
   checked (gen_check_item sets it; NULL outside one). */
void gen_set_env(GenCtx *g, const Env *e);
const Env *gen_env(const GenCtx *g);

/* The Generics of a declaration: recorded by collect as it builds the
   table, read by gen_of, env_add_implied (the ADT's `where`) and env_of. Unit
   tests record theirs with gfix.h's fx_gen_def. */
void gen_def(GenCtx *g, Decl d, const Generics *gen);

/* Instantiation bookkeeping (consumed by lower). */
typedef struct Inst {
    uint32_t id; Decl def;
    const Type *const *targs; uint32_t ntargs;          /* erased */
    const ConstTerm *const *cargs; uint32_t ncargs;     /* const arguments: part of the key */
    Pos first_use; Unit unit;
} Inst;
Inst *inst_intern(GenCtx *g, Decl def, const Type *const *targs, uint32_t n,
                  const ConstTerm *const *cargs, uint32_t nc, Pos at, Unit unit);
void insts_free(InstTable *t);               /* frees the key map only */
uint32_t inst_count(const GenCtx *g);
const Inst *inst_get(const GenCtx *g, uint32_t id);
/* generics (carry): const accessors for the two argument vectors the
   dump format (gen_dump_insts) and the lowering stage's monomorphiser read. `n` may be NULL. */
static inline const Type *const *inst_targs(const Inst *in, uint32_t *n) {
    if (n) *n = in ? in->ntargs : 0;
    return in ? in->targs : NULL;
}
static inline const ConstTerm *const *inst_cargs(const Inst *in, uint32_t *n) {
    if (n) *n = in ? in->ncargs : 0;
    return in ? in->cargs : NULL;
}

/* Well-formedness of written types (Q156). */
typedef enum { WF_SIGNATURE, WF_LOCAL, WF_FIELD, WF_CAST, WF_ARG, WF_ALIAS, WF_DYN } WfWhere;
uint32_t wf_check(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where);   /* diagnostics added; returns errors */
void wf_note(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where);        /* queued */
uint32_t wf_drain(GenCtx *g);

/* Calls of generics (Requirement 16). */
typedef struct GCall {
    Decl callee; const Generics *gen; Subst sb;
    uint32_t nexplicit; bool inferred;
} GCall;
bool gcall_open(GenCtx *g, GCall *c, Decl callee, const Generics *gen, const TyArg *explicit_args, uint32_t n, Pos at);   /* E309/E308 */
uint32_t gcall_close(GenCtx *g, const Env *e, GCall *c, Pos call_at);       /* E505 per predicate; interns the instantiation */
/* Bind a method's leading type-head parameters (gen->nhead) in `sb` from an
   applied receiver type `head_ty` (`Vec(usize)` in `Vec(usize).new`), the
   same two-key way gcall_open does for an explicit parameter. */
bool gcall_apply_head(GenCtx *g, Subst *sb, Decl callee, const Generics *gen,
                      const Type *head_ty, Pos at);
/* generics (check_call.c): E305 at a call of an inferred function
   (type-inference.md §2, Q100). `callee` is a private function whose
   signature omits whole parameter or result types (a scheme from);
   `inst_sig` is its signature with the scheme's fresh variables instantiated
   (a TY_FN). Every parameter, or the result, that the definition omitted or
   wrote as a whole-type hole and that this instantiation solves to a
   non-plain-value type is E305 at `at`, naming the witness to write in the
   callee's signature (the type checker's sig_finish reports the same rule at the definition
   for a variable the body already solved). Returns the errors added. */
uint32_t gcall_inferred_e305(GenCtx *g, Decl callee, const Type *inst_sig, Pos at);

/* Alias expansion (generics.md §3). */
const Type *alias_expand(GenCtx *g, const Env *e, Decl alias, const TyArg *args, uint32_t n, Pos at);

/* Definition-time checks and the stage entry. */
/* collect_gen.c: the `Generics` of every item of the unit (and gen_def);
   collect_req.c: the `Req` of every requirement item, bound to the
   prelude names through GenHost.wk; collect_sat.c: the `Sat` records of
   the unit and their coherence check (coh_add, after all are collected).
   's gen_check_unit calls them in this order. */
void gen_collect_unit(GenCtx *g, Unit u);
void gen_resolve_typeof_unit(GenCtx *g, Unit u);
uint32_t req_collect_unit(GenCtx *g, Unit u);
uint32_t sat_collect_unit(GenCtx *g, Unit u);
/* The ReqId of one requirement declaration, collected on demand (a
   prerequisite or a `where` constraint of another item names a requirement
   that may live in a prelude unit that was never passed to
   req_collect_unit). 0 when `req_decl` is not a requirement. */
ReqId gen_collect_req(GenCtx *g, Decl req_decl);
/* generics (check_sat.c): the satisfaction checks (Requirement 11). `sat_check`
   checks one collected satisfaction by id; `sat_check_unit` checks every
   satisfaction of the unit that is not imported and records their
   (substituted operation signature, bound function signature, deferred
   lifetime check) pairs for borrowck (`sat_pairs`, reqs.h).
   calls `sat_check_unit` after satisfaction coherence and the declaration
   rules, before `wf_drain` and the bodies. */
uint32_t sat_check(GenCtx *g, SatId id);
uint32_t sat_check_unit(GenCtx *g, Unit u);
uint32_t gen_check_unit(GenCtx *g, Unit u);                                  /* collect, coherence, satisfactions, wf, bodies */
/* collect the unit's requirements and satisfactions and install the generics stage's
   TcGenHooks/SatHost; cmd_check calls it before sema_check_unit types the
   non-generic bodies (their calls to generics need the hooks and the tables).
   gen_check_unit calls it too when it has not run yet. */
uint32_t gen_prepare_unit(GenCtx *g, Unit u);
/* The two golden dumps (`--dump-reqs`, `--dump-insts`; 's ok_reqs_dump,
   D14's ok_inst_dump), filled by gen_driver.c. */
void gen_dump_reqs(GenCtx *g, FILE *out);
void gen_dump_insts(GenCtx *g, FILE *out);
const Generics *gen_of(const GenCtx *g, Decl d);
const Env *env_of(GenCtx *g, Decl d);
void gen_e512(GenCtx *g, Pos at, const Env *e, const Type *recv, const char *what);
uint32_t deref_check_self_methods(GenCtx *g, const Type *adt, const Decl *methods, uint32_t n);   /* E321 */

/* generics (check_wf.c): declaration-level well-formedness. `wf_check_unit`
   checks the fields and variant payloads of every declaration of the unit
   with the declaration's own environment (propagation through fields, Q156)
   and returns the errors added; `wf_note`/`wf_drain` are the queued form for
   body checks. `wf_union_field_violation` returns the reason a type is not
   allowed as an untagged union field, or NULL. */
uint32_t wf_check_unit(GenCtx *g, Unit u);
const char *wf_union_field_violation(GenCtx *g, const Type *t);

/* generics (decl_rules.c): the definition-time declaration rules (Requirement
   2, B.3 prerequisite cycles, requirement parameter kinds, B.5 parameter
   occurrence, E321). 's driver calls `decl_rules_unit` after collection
   and satisfaction coherence, before satisfaction checks and wf. */
uint32_t decl_rules_item(GenCtx *g, Decl d);
uint32_t decl_rules_unit(GenCtx *g, Unit u);

/* generics (check_body.c): the assumption environment and the body pass.
   `gen_body_env` builds the `Env` of one definition: its `where` predicates
   and their prerequisite closure (`env_new`), plus the implied bounds of
   S(params) when the definition is a method of `S` (the `where` of S's head
   application, substituted with the method's leading `nhead` parameters), a
   satisfaction whose first argument is `S(params)`, or - - any
   function or method whose parameter or return types mention `S(args...)`
   anywhere, recursively through type arguments (the `where` of every such
   application, `env_add_implied_type`, Q156).
   `env_of` is the same environment (the accessor declared above).
   `gen_check_body` checks one generic definition's body once, with that
   environment installed through `tc_set_genv` (and `gen_set_env`), through
   the type checker's `tc_check_fn_body`, then drains `wf` (`wf_drain`); a satisfaction
   checks the bodies of its bound functions in its environment. It skips a
   declaration that is not generic, has no body, or is an instantiation: the
   body is checked once here and never per instantiation. `gen_check_bodies_unit`
   runs it over the generic items of a unit; 's driver calls it after wf.
   Both return the errors added. */
Env *gen_body_env(GenCtx *g, Decl d);
uint32_t gen_check_body(GenCtx *g, Decl d);
uint32_t gen_check_bodies_unit(GenCtx *g, Unit u);
/* ---- generics solve_req.c (the OB_REQ obligation handler) ---- */

/* Install the OB_REQ handler on `in` for a generic call or body checked under
   `e`. The handler answers a requirement predicate once its arguments are
   concrete (req_resolve), improves the rest of a determining tuple through
   req_improve while a variable remains, returns OBR_STUCK while any argument
   is still a variable, and reports E505 through diag_unsat on failure. */
void solve_req_install(Infer *in, GenCtx *g, const Env *e);
/* Queue `p` (a `where` predicate) as a deferred OB_REQ obligation. The
   obligation keeps a snapshot of the predicate in the GenCtx arena, so `p`
   itself need not outlive the call. `why` (may be NULL) becomes the E505
   note that says where the constraint came from ("required by the where
   clause of `max`"). It is solved by infer_solve/infer_finish. */
void solve_req_defer(Infer *in, GenCtx *g, Pos at, const Pred *p, const char *why);

/* Scheme generalisation entry for scheme.c. `vars` are the still-free
   scheme variables of a private function (each a TY_VAR with scheme = true,
   in the order they become the function's leading `T: type` parameters);
   `name` may be 0 to let the routine synthesize `T0`, `T1`,....

   Returns a Generics with owner `fn` whose parameters are those variables and
   whose `where` predicates are `reqs` with the variables replaced by the new
   parameters, or NULL when there is nothing to generalise (no variables and
   no predicates). Each variable is bound to its new TY_PARAM (owner `fn`,
   index i), so a following `ty_zonk(g->tc, t)` over the signature's types
   yields the parameterised signature. The caller records the result with
   gen_def. `infer_finish` must already have run on the body's Infer. */

/* ---- generics op_lookup.c (the type checker's TcGenHooks.param_use) ---- */

/* The param_use hook: `self` is the GenCtx. Resolves an operator, method
   call, field access, index, `for` or deref on an abstract operand from the
   constraints in the body's Env (where + prerequisite closure): an operation
   of a requirement applied to the operand's parameter, unqualified when
   unambiguous, qualified `R.op`, or the operator's requirement of
   generics.md §4; anything else is E512 (gen_e512) and TY_ERR. */
const Type *gen_param_use(void *self, struct Tc *tc, struct HirExpr *e, ParamUse use,
                          const Type *recv);

#endif
