#ifndef SC_SEMA_GENERICS_H
#define SC_SEMA_GENERICS_H

/* M4a A01: the requirement core's context, parameters, environment and
   instantiation table.  M4a does not include HIR headers: everything it needs
   from M2 arrives through GenHost (six callbacks), and unit tests fake it with
   tests/unit/gfix.h.

   M4b B01 reconciled.  `Decl` and `Unit` (tyops.h) are opaque `const void *`
   so that the M4a library (coherence, dispatch, orphan, sattab, env,
   req_builtin, sat_host) stays HIR-free.  In the compiler a `Decl` is M2's
   `HirDef *` (the `HirItem` alias) and a `Unit` is `HirUnit *` -- the same
   handles `Type.decl` and M3's `SatHost` carry.  `sema/gen_hir.h` is the one
   place that names that mapping and reads M2's HIR payloads
   (`HirGenerics`, `as.req`, `as.sat`, `as.law`); `gen_stage.c` is the one
   place that builds a `GenCtx` for a session and supplies the `GenHost` over
   the merged M2/M3 headers. */

#include <stdio.h>

#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "sema/types.h"
#include "sema/typer.h"
#include "sema/tyops.h"
#include "sema/infer.h"
/* M4b B01 reconciliation: M1's syntax/ast.h already defines GParamKind with
   the same three enumerators (GP_TYPE/GP_LIFETIME/GP_CONST, GP_TYPE = 1; it is
   the NK_GPARAM auxiliary).  M4a's own typedef of that name clashed as soon as
   a translation unit included sema.h and reqs.h together, so M4 shares M1's
   type -- and a collect pass copies a parameter's `aux` straight into
   `GParam.kind` without a translation table. */
#include "syntax/ast.h"

typedef uint32_t ReqId;                       /* 0 = none */
typedef uint32_t SatId;

typedef struct GParam {
    Sym name; GParamKind kind;                /* GParamKind: syntax/ast.h */
    const Type *cty;                          /* GP_CONST: integer, bool or char type */
    const uint32_t *outlives; uint32_t nout;  /* GP_LIFETIME: indices of the lifetimes it must outlive */
} GParam;
typedef struct Pred { ReqId req; const Type **args; uint32_t nargs; Pos at; } Pred;
typedef struct Generics {
    Decl owner;
    GParam *params; uint32_t nparams;
    uint32_t nhead;                           /* methods: leading params declared on the type head */
    Pred *where; uint32_t nwhere;
} Generics;

typedef enum { DC_ADT, DC_ALIAS, DC_FN, DC_REQ, DC_SAT, DC_OTHER } DefClass;

/* What M4a needs beyond M3's TyHost; unit tests fake it with tests/unit/gfix.h
   and gen_stage.c supplies the one over the merged M2 HIR (a `Decl` is
   `const HirDef *`, a `Unit` is `const HirUnit *`; see sema/gen_hir.h).
   M4b B01 reconciliation against the merged headers:
     - `wk` takes a PreludeReq value, but M2's `WkId` (prelude.h) does not name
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
    /* A14/A17: the printable name of a unit ("std/vec", "user.sc"), for the
       E506/E507 notes that name where a satisfaction was written.  NULL keeps
       diag_req.c's fallback, which describes a place by the declaration that
       defines it (correct, only less direct). */
    Sym      (*unit_name)(void *ud, Unit u);
} GenHost;

typedef struct GenHooks {                     /* default installed by gen_new: permissive */
    void *ud;
    bool (*send_sync)(void *ud, const Type *t, uint32_t prelude_req);   /* M5 installs the structural table; prelude_req is a PreludeReq (reqs.h: PR_SEND/PR_SYNC) */
} GenHooks;

/* own(T) -> dyn_own(R + a): lifetimes of T must outlive a. Recorded per definition for M5 (Requirement 25). */
typedef struct DynOutlives { const void *expr; const Type *payload; const Region *bound; Pos at; } DynOutlives;

typedef struct ReqReg ReqReg;
typedef struct SatTable SatTable;
typedef struct InstTable InstTable;
typedef struct WfQueue WfQueue;

struct Env;
typedef struct GenCtx {
    Arena *ar; TyCtx *tc; Interner *in; Diags *dg;
    GenHost host; GenHooks hooks;
    ReqReg *reqs; SatTable *sats; InstTable *insts; WfQueue *wfq;
    struct Tc *tcx;                           /* M3's checker state, set by gen_hooks.c; NULL in unit tests */
    /* The environment of the definition being checked now (A16): set by
       gen_check_item around a generic body, read by req_builtin's ParamOracle,
       which M3 calls without an Env argument.  NULL outside a generic body. */
    const struct Env *curenv;
} GenCtx;

GenCtx *gen_new(Arena *ar, TyCtx *tc, Interner *in, Diags *dg, const GenHost *host);
/* Releases the tables' hash maps (their nodes live in the arena).  Unit tests
   call it from their fixture teardown so the suite is leak-clean. */
void gen_free(GenCtx *g);
struct Sema;
/* Defined in gen_stage.c: the `generics` SemaPlugin creates the session's
   GenCtx at install and keeps it in a small per-Sema table; gen_ctx returns
   it (NULL before install or for another session).  gen_set_hooks is M5's
   entry: it replaces the permissive default `send_sync` answer. */
GenCtx *gen_ctx(struct Sema *s);                                             /* the session's GenCtx, created by M4's `generics` plugin at session init */
void gen_set_hooks(GenCtx *g, const GenHooks *h);                            /* M5 calls it from its plugin install */
uint32_t gen_dyn_obligations(const GenCtx *g, Decl fn, const DynOutlives **out);   /* M5: region constraints of coercions in fn */
char *gen_fmt_pred(GenCtx *g, const Pred *p);                                /* "Ord(Vec(i32))" */

/* M4b B17: fills M3's TcGenHooks (typer.h), installs them with
   tc_set_gen_hooks and sets g->tcx from g->tc's session checker.  Returns
   false without touching anything when the GenCtx has no Tc (a plugin
   installed too early).  gen_stage.c carries a stub until gen_hooks.c lands. */
bool gen_hooks_install(GenCtx *g);

/* Assumption environment of one definition. */
struct Env {
    const Generics *gen;
    Pred *facts; uint32_t nfacts;             /* where + prerequisite closure + implied bounds, regions erased */
    Decl self_adt;                            /* the type whose own method/satisfaction this is, NULL if none */
};
typedef struct Env Env;
Env *env_new(GenCtx *g, const Generics *gen);                                /* where + closure */
void env_add_implied(GenCtx *g, Env *e, const Type *adt_app);                /* Q156: the where of S(params), substituted */
void env_add(GenCtx *g, Env *e, const Pred *p);                              /* adds p and its prerequisite closure */
bool env_has(const GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n);
/* The environment M3's ParamOracle answers from while a generic body is
   checked (gen_check_item sets it; NULL outside one). */
void gen_set_env(GenCtx *g, const Env *e);
const Env *gen_env(const GenCtx *g);

/* The Generics of a declaration: recorded by collect (M4b) as it builds the
   table, read by gen_of, env_add_implied (the ADT's `where`) and env_of.  Unit
   tests record theirs with gfix.h's fx_gen_def. */
void gen_def(GenCtx *g, Decl d, const Generics *gen);

/* Instantiation bookkeeping (consumed by M6). */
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
/* M4b B01 (ISS-650 carry): const accessors for the two argument vectors the
   dump format (gen_dump_insts) and M6's monomorphiser read.  `n` may be NULL. */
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

/* Alias expansion (generics.md §3). */
const Type *alias_expand(GenCtx *g, const Env *e, Decl alias, const TyArg *args, uint32_t n, Pos at);

/* Definition-time checks and the stage entry (M4b). */
void gen_collect_unit(GenCtx *g, Unit u);
uint32_t gen_check_unit(GenCtx *g, Unit u);                                  /* collect, coherence, satisfactions, wf, bodies */
/* The two golden dumps (`--dump-reqs`, `--dump-insts`; B29's ok_reqs_dump,
   D14's ok_inst_dump).  B18's gen_driver.c fills both; gen_stage.c carries
   no-op stubs until then, so the stage links and prints nothing. */
void gen_dump_reqs(GenCtx *g, FILE *out);
void gen_dump_insts(GenCtx *g, FILE *out);
const Generics *gen_of(const GenCtx *g, Decl d);
const Env *env_of(GenCtx *g, Decl d);
void gen_e512(GenCtx *g, Pos at, const Env *e, const Type *recv, const char *what);
uint32_t deref_check_self_methods(GenCtx *g, const Type *adt, const Decl *methods, uint32_t n);   /* E321 */
/* ---- M4b B08: solve_req.c (the OB_REQ obligation handler) ---- */

/* Install the OB_REQ handler on `in` for a generic call or body checked under
   `e`.  The handler answers a requirement predicate once its arguments are
   concrete (req_resolve), improves the rest of a determining tuple through
   req_improve while a variable remains, returns OBR_STUCK while any argument
   is still a variable, and reports E505 through diag_unsat on failure. */
void solve_req_install(Infer *in, GenCtx *g, const Env *e);
/* Queue `p` (a `where` predicate) as a deferred OB_REQ obligation.  The
   obligation keeps a snapshot of the predicate in the GenCtx arena, so `p`
   itself need not outlive the call.  `why` (may be NULL) becomes the E505
   note that says where the constraint came from ("required by the where
   clause of `max`").  It is solved by infer_solve/infer_finish. */
void solve_req_defer(Infer *in, GenCtx *g, Pos at, const Pred *p, const char *why);

/* Scheme generalisation entry for scheme.c (B16).  `vars` are the still-free
   scheme variables of a private function (each a TY_VAR with scheme = true,
   in the order they become the function's leading `T: type` parameters);
   `name` may be 0 to let the routine synthesize `T0`, `T1`, ....

   Returns a Generics with owner `fn` whose parameters are those variables and
   whose `where` predicates are `reqs` with the variables replaced by the new
   parameters, or NULL when there is nothing to generalise (no variables and
   no predicates).  Each variable is bound to its new TY_PARAM (owner `fn`,
   index i), so a following `ty_zonk(g->tc, t)` over the signature's types
   yields the parameterised signature.  The caller records the result with
   gen_def.  `infer_finish` must already have run on the body's Infer. */
typedef struct SchemeVar { const Type *var; Sym name; } SchemeVar;
Generics *scheme_generalise(GenCtx *g, Decl fn, SchemeVar *vars, uint32_t nvars,
                            const Pred *reqs, uint32_t nreqs);

/* ---- M4b B09: op_lookup.c (M3's TcGenHooks.param_use) ---- */

/* The param_use hook: `self` is the GenCtx.  Resolves an operator, method
   call, field access, index, `for` or deref on an abstract operand from the
   constraints in the body's Env (where + prerequisite closure): an operation
   of a requirement applied to the operand's parameter, unqualified when
   unambiguous, qualified `R.op`, or the operator's requirement of
   generics.md §4; anything else is E512 (gen_e512) and TY_ERR. */
const Type *gen_param_use(void *self, struct Tc *tc, struct HirExpr *e, ParamUse use,
                          const Type *recv);

#endif
