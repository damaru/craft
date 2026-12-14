#ifndef SC_SEMA_GENERICS_H
#define SC_SEMA_GENERICS_H

/* M4a A01: the requirement core's context, parameters, environment and
   instantiation table.  M4a does not include HIR headers: everything it needs
   from M2 arrives through GenHost (six callbacks), and unit tests fake it with
   tests/unit/gfix.h. */

#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "sema/types.h"
#include "sema/typer.h"
#include "sema/tyops.h"

typedef uint32_t ReqId;                       /* 0 = none */
typedef uint32_t SatId;

typedef enum { GP_TYPE, GP_LIFETIME, GP_CONST } GParamKind;
typedef struct GParam {
    Sym name; GParamKind kind;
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

typedef struct GenHost {                      /* what M4a needs beyond TyHost; unit tests fake it */
    void *ud;
    Unit     (*decl_unit)(void *ud, Decl d);
    DefClass (*decl_class)(void *ud, Decl d);
    Sym      (*decl_name)(void *ud, Decl d);
    bool     (*unit_is_prelude)(void *ud, Unit u);
    bool     (*unit_imports)(void *ud, Unit from, Unit to);                   /* transitive */
    Decl     (*wk)(void *ud, uint32_t prelude_req);                           /* M2 wk_get: declaration of a prelude name, NULL if absent */
    /* A14/A17: the printable name of a unit ("std/vec", "user.sc"), for the
       E506/E507 notes that name where a satisfaction was written.  NULL keeps
       diag_req.c's fallback, which describes a place by the declaration that
       defines it (correct, only less direct). */
    Sym      (*unit_name)(void *ud, Unit u);
} GenHost;

typedef struct GenHooks {                     /* default installed by gen_new: permissive */
    void *ud;
    bool (*send_sync)(void *ud, const Type *t, uint32_t prelude_req);   /* M5 installs the structural table */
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
GenCtx *gen_ctx(struct Sema *s);                                             /* the session's GenCtx, created by M4's `generics` plugin at session init */
void gen_set_hooks(GenCtx *g, const GenHooks *h);                            /* M5 calls it from its plugin install */
uint32_t gen_dyn_obligations(const GenCtx *g, Decl fn, const DynOutlives **out);   /* M5: region constraints of coercions in fn */
char *gen_fmt_pred(GenCtx *g, const Pred *p);                                /* "Ord(Vec(i32))" */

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
const Generics *gen_of(const GenCtx *g, Decl d);
const Env *env_of(GenCtx *g, Decl d);
void gen_e512(GenCtx *g, Pos at, const Env *e, const Type *recv, const char *what);
uint32_t deref_check_self_methods(GenCtx *g, const Type *adt, const Decl *methods, uint32_t n);   /* E321 */
#endif
