#ifndef SC_SEMA_REQS_H
#define SC_SEMA_REQS_H

/* generics A01: requirements, implementations, the implementation table, coherence,
   dispatch and the SatHost the type checker's typer queries.

   generics reconciliation against the merged typeck/sema headers:
     - `gen_sat_host` implements the type checker's `SatHost` (sema/typer.h) and is installed
       with `tc_set_sat_host`; `sat_host_install` also registers the ParamOracle
       (`tyctx_set_param_oracle`, types.h).
     - The records here are filled by the generics stage's collect_* pass from the resolver's HIR and
       AST. the resolver's hir.h carries the payloads (`as.req {gen, prereqs, ops,
       laws}`, `as.sat {gen, req, args, ops, laws}`, `as.law {gen, prop, mode}`)
       but fills `as.req.gen/ops/laws`, `as.sat.gen/ops/laws` and `as.law.gen`
       only when a unit is read back from its.sci (exports.c); for the unit
       being compiled the item's AST (`HirDef.ast`, the parser's Node: NK_REQUIREMENT,
       NK_SATISFY, NK_LAW, NK_CONST, NK_SAT_LAW, NK_SAT_CONTRACT) is the
       authoritative form. `ReqOp.contracts`, `ReqLaw.hir` and `SatBind.expr`
       hold that AST / HIR pointer opaquely. */

#include "sema/generics.h"

typedef enum { SELF_NONE, SELF_REF, SELF_MUT, SELF_OWN, SELF_VAL } SelfMode;
/* The `by MODE` of a law line or contract: sema stores the word as a Sym
   ("proof", "test", "assume", "check"; genh_law_mode_of maps it). */
typedef enum { LM_PROOF, LM_TEST, LM_ASSUME, LM_CHECK } LawMode;

typedef struct ReqOp {
    Sym name; Decl def; Generics gen;         /* gen.owner = def; own params and own where; elided lifetimes stay RG_ELIDED (borrowck elides) */
    const Type *sig;                          /* TY_FN over the protocol's and the operation's own params */
    SelfMode self; bool has_requires;
    const void *contracts;                    /* opaque HIR/AST of requires/ensures (NK_CONTRACT), unchecked */
    Pos at;
} ReqOp;
typedef struct ReqLaw { Sym name; Decl def; uint32_t nparams; const void *hir; Pos at; } ReqLaw;   /* hir: the NK_LAW / NK_SAT_LAW Node */

enum {
    /* (bit 1 retired: - determining is no longer a prelude-name flag
       but the `out` parameter shape of the protocol's signature.) */
    RQ_COMPILER_ONLY = 2,                     /* Copy Zeroable Integer Plain; plain-enum PartialEq/Eq via req_builtin */
    RQ_UNIT_ONLY     = 4,                     /* Drop Deref DerefMut Send Sync: type's own unit, declared type as first argument */
    RQ_PRELUDE       = 8,
    RQ_UNSAFE_OK     = 16,                    /* Send Sync */
    RQ_STRUCTURAL    = 32                     /* Send Sync: answered by the hook */
};
typedef struct Req {
    ReqId id; Decl def; Sym name; Unit unit;
    Generics gen;                             /* params all GP_TYPE or GP_CONST; where = prerequisites */
    ReqOp *ops; uint32_t nops;
    ReqLaw *laws; uint32_t nlaws;
    uint32_t flags;
    Pos at;
} Req;

/* The prelude requirements. Their names are the prelude declarations of the
   same spelling (req_known_name); gen_hir.h's genh_prelude_decl resolves one
   in `prelude_scope`, which is the table the resolver's wk_get(Sema*, WkId) reads too.
   WkId (prelude.h) names only 18 of these 28, so GenHost.wk must not send
   every PreludeReq to wk_get. */
typedef enum {
    PR_COPY, PR_ZEROABLE, PR_INTEGER, PR_DROP, PR_SEND, PR_SYNC, PR_PLAIN,
    PR_PARTIAL_EQ, PR_EQ, PR_PARTIAL_ORD, PR_ORD,
    PR_ADD, PR_SUB, PR_MUL, PR_DIV, PR_REM,
    PR_INDEX, PR_INDEX_REF, PR_INDEX_MUT, PR_INDEX_SET,
    PR_AS_SLICE, PR_AS_SLICE_MUT, PR_AS_STR,
    PR_DEREF, PR_DEREF_MUT, PR_ITERATOR, PR_INTO_ITER, PR_ERR_FROM,
    PR__COUNT
} PreludeReq;

ReqId req_add(GenCtx *g, const Req *r);                     /* copies; assigns id */
const Req *req_get(const GenCtx *g, ReqId id);
ReqId req_by_decl(const GenCtx *g, Decl d);
uint32_t req_count(const GenCtx *g);
ReqId req_known(const GenCtx *g, PreludeReq k);
const char *req_known_name(PreludeReq k);                   /* "PartialEq"... */
bool req_bind_known(GenCtx *g, ReqId id);                   /* binds id when GenHost.wk names its decl; sets RQ_* flags */
int req_op_index(const Req *r, Sym name);                   /* -1 if none */
/* Prerequisites of R(args), transitively, substituted; out is arena-allocated. */
uint32_t req_closure(GenCtx *g, ReqId r, const Type *const *args, uint32_t n, Pred **out);

typedef struct SatBind { uint32_t op; Decl fn; const void *expr; Pos at; } SatBind;
typedef struct SatLaw { uint32_t law; LawMode mode; Pos at; } SatLaw;
typedef struct SatClause { uint32_t op; bool ensures; LawMode mode; Pos at; } SatClause;   /* `requires/ensures by MODE;` (B.5, proof) */
typedef struct Sat {
    SatId id; Decl def; ReqId req; Unit unit;
    Generics gen;                             /* gen.owner = def */
    const Type **args; uint32_t nargs;
    bool is_unsafe, imported;
    uint32_t may_dangle;                      /* Drop implementation: may_dangle bitmask over gen.params (Q192/Q207) */
    SatBind *binds; uint32_t nbinds;
    SatLaw *laws; uint32_t nlaws;
    SatClause *clauses; uint32_t nclauses;
    Pos at;
} Sat;
const Sat *sat_get(const GenCtx *g, SatId id);

/* (substituted operation signature, bound function) per binding, recorded by
   check_sat for the borrow checker's Q154 check. `fn_sig` is the instantiated
   bound-function signature with its regions: generics compares the non-lifetime
   structure (exact `shape` equality) and decides the region-kind direction
   rules it can (`static` outlives every region, nothing else outlives
   `static`); `life_deferred` marks that a named/elided region pair still
   needs the borrow checker's variance solver. borrowck enforces lifetime subsumption from
   `(op_sig, fn_sig)` (borrow-checker.md §10.6, rules.md B.3 Q154). */
typedef struct SatPair {
    uint32_t op; const Type *op_sig; Decl fn; const Type *fn_sig;
    bool life_deferred; Pos at;
} SatPair;
uint32_t sat_pairs(const GenCtx *g, SatId id, const SatPair **out);

/* Placement (H.3, Q138). */
typedef struct Head { bool has; Decl decl; } Head;
Head orphan_head(const GenCtx *g, const Type *t);           /* strips ref mut own gc slice slice_mut array */
typedef enum { PLACE_OK, PLACE_BAD } Place;
Place orphan_place(const GenCtx *g, const Sat *s);          /* H.3 places 1 and 2, UNIT_ONLY rule, prelude-as-one-unit */

/* The PreludeReq that `req_bind_known` bound to `r`, or PR__COUNT when `r` is
   not a prelude name (coherence's compiler-only rule, dispatch's builtin
   answers, the host's protocol mapping all need it). */
PreludeReq req_prelude_of(const GenCtx *g, ReqId r);

/* Table. */
SatId sattab_add(GenCtx *g, const Sat *s);                  /* copies; no checks */
uint32_t sattab_count(const GenCtx *g);
typedef struct SatList { const SatId *ids; uint32_t n; } SatList;
SatList sattab_candidates(const GenCtx *g, ReqId r, const Type *first_arg);   /* bucket(first_arg) then WILD, insertion order */
SatList sattab_of_req(const GenCtx *g, ReqId r);    /* all buckets; coherence uses it only for a WILD first argument */
void sattab_free(SatTable *t);                      /* frees the bucket map only */

/* Coherence (H.2). Two implementations either cannot overlap, do overlap, or
   *may* overlap: their tuples unify only under the assumption that a
   CONST_NEUTRAL term equals a closed one (G.5.3), so the overlap is possible
   and must be reported rather than assumed away. */
typedef enum { OVERLAP_NONE, OVERLAP_YES, OVERLAP_POSSIBLE } Overlap;
bool sat_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type ***tuple);   /* tuple: unified args, arena; true for OVERLAP_YES only */
Overlap sat_overlap_ex(GenCtx *g, const Sat *a, const Sat *b, const Type ***tuple);
uint32_t coh_add(GenCtx *g, const Sat *s);                  /* E507/E506 checks, then sattab_add; returns errors, 0 = added */
uint32_t coh_check_all(GenCtx *g);                          /* every pair per protocol; used at link (H.3 link check) */

/* Dispatch (H.4). */
typedef enum { RES_FOUND, RES_ASSUMED, RES_BUILTIN, RES_NONE, RES_WHERE_FAILED, RES_CYCLE, RES_STUCK } ResKind;
typedef enum { RM_STRICT, RM_QUERY } ResMode;
typedef struct Resolution {
    ResKind kind;
    const Sat *sat;                           /* RES_FOUND, RES_WHERE_FAILED */
    Subst sb;                                 /* matched parameters of sat */
    Pred failed;                              /* RES_WHERE_FAILED: innermost failing predicate; RES_CYCLE: the repeated one */
    Pred *chain; uint32_t nchain;             /* predicates being resolved, outermost first */
} Resolution;
Resolution req_resolve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n, ResMode mode);
bool req_holds(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n);
uint32_t diag_unsat(GenCtx *g, Pos at, const Resolution *res, ReqId r, const Type *const *args, uint32_t n, const char *why);  /* E505 + notes */

/* Functional dependencies (rules.md H.2): a protocol's `out`
   parameters are determined by its input (non-`out`) tuple. `req_nin` is the
   number of leading input parameters (all parameters when nothing is `out`);
   `req_nout` the number of `out` parameters (0 when the protocol is not
   determining). `out` parameters are trailing: the parser, the prelude and
   the `.crafti` reader all keep that order, and a protocol with an `out`
   parameter anywhere but the tail is treated as having none. */
uint32_t req_nin(const Req *r);
uint32_t req_nout(const Req *r);

/* Determining improvement: with the input tuple concrete, the `out` arguments
   of the unique implementation (Requirement 22). */
bool req_improve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n, const Type ***out_args);

/* Compiler-provided implementations beyond the type checker's structural Copy/Zeroable/Integer. */
bool req_builtin(GenCtx *g, const Env *e, PreludeReq k, const Type *t);     /* abstract leaves through env; plain-enum PartialEq/Eq; delegates to ty_is_copy etc. */
bool req_builtin_domain(GenCtx *g, PreludeReq k, const Type *t);            /* is t in what the compiler implements (E506 on a user implement) */
/* Registers the ParamOracle with the TyCtx (tyctx_set_param_oracle), so that
   ty_is_copy/ty_is_zeroable/ty_needs_drop answer for an abstract leaf from the
   environment `gen_set_env` recorded. Idempotent; sat_host_install calls it. */
void param_oracle_install(GenCtx *g);

/* The host the type checker's typer queries. gen_sat_host is a static host (no `self`): it
   recovers the GenCtx from the TyCtx argument, which sat_host_install maps, so
   several contexts can be installed without a shared mutable host record. */
extern const SatHost gen_sat_host;                          /* query -> req_resolve + req_improve; op -> Sat.binds */
/* All or nothing: installs the table host for `g->tcx` and the ParamOracle
   together, and returns false without installing either when `g->tcx` is not
   set (a generics plugin that installed too early). A half-wired state - the
   oracle answering abstract leaves while every other question goes to the
   level-0 host - is what this prevents. Idempotent; generics calls it from
   gen_stage after gen_hooks set g->tcx. */
bool sat_host_install(GenCtx *g);
void sat_host_forget(GenCtx *g);                            /* gen_free: drop the g->tc mapping */

/* ---- diagnostics owned by diag_req.c (A14) ---- */

/* E506 for two implementations of one protocol that overlap on `tuple`
   (`n` entries; NULL and 0 when the caller has no unified tuple). Adds one
   note per implementation and returns 1. */
uint32_t diag_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type *const *tuple, uint32_t n);
/* E506 for two implementations that *may* overlap: the tuples unify only when a
   CONST_NEUTRAL term is assumed equal to a closed one (H.2, G.5.3), so the
   overlap is possible and is reported rather than assumed away. */
uint32_t diag_possible_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type *const *tuple, uint32_t n);
/* E506 for an implementation the compiler already answers for (`Copy`,
   `Zeroable`, `Integer`, a plain enum's `PartialEq`/`Eq`: Q77, Q179, Q136,
   Q184, decision) or for a plain `implement Send`/`Sync` that must be
   `unsafe` (concurrency.md §3). `why` becomes the note. */
uint32_t diag_provided(GenCtx *g, const Sat *s, const char *why);
/* E506 for both `AsSlice(T, _)` and `AsStr(T, _)`: language Q139's
   "range-index view implemented twice". */
uint32_t diag_view_twice(GenCtx *g, const Sat *a, const Sat *b, const Type *const *tuple, uint32_t n);
/* E507 naming the two legal places: the unit that declares the protocol
   and the unit that declares the head type of the first argument. */
uint32_t diag_placement(GenCtx *g, const Sat *s);

#endif
