#ifndef SC_SEMA_TYOPS_H
#define SC_SEMA_TYOPS_H

/* generics A01: the type-level operations of the requirement tables. Nothing here
   reads HIR or the checker state: a declaration is an opaque `const void *`
   (the resolver's HirItem *, as in Type.decl) and a unit likewise (the resolver's HirUnit *), so
   the whole file set is testable with the fakes of tests/unit/gfix.h. */

#include "arena.h"
#include "sema/types.h"

typedef const void *Decl;                       /* HirItem *, as Type.decl */
typedef const void *Unit;                       /* HirUnit * */
typedef struct TyArg {
    enum { TA_TYPE, TA_REGION, TA_TERM } k;
    const Type *ty; const Region *rg; const ConstTerm *term;
} TyArg;

typedef struct { Decl owner; uint32_t idx; TyArg val; } SubstEnt;      /* type and const parameters, keyed by (decl, idx) */
typedef struct { const Region *from; const Region *to; } RgEnt;        /* named lifetime parameters, keyed by interned Region */
typedef struct Subst { Arena *ar; SubstEnt *e; uint32_t n, cap; RgEnt *r; uint32_t nr, capr; } Subst;

void subst_init(Subst *s, Arena *ar);
void subst_bind(Subst *s, Decl owner, uint32_t idx, TyArg v);
void subst_bind_rg(Subst *s, const Region *from, const Region *to);
const TyArg *subst_get(const Subst *s, Decl owner, uint32_t idx);      /* NULL if unbound */
const Type *ty_apply(TyCtx *tc, const Type *t, const Subst *s);        /* types, lifetimes, const terms */
#define ty_erase(t) ((t)->shape)                                        /* pointer equality then ignores lifetimes */
bool ty_has_param(const Type *t);                                       /* TF_HAS_PARAM */
bool ty_has_owner(const Type *t, Decl owner);

typedef struct Unifier Unifier;
Unifier *unif_new(Arena *ar);
/* Parameters owned by oa or ob are variables, all others rigid. Regions are ignored. true = the tuples unify. */
bool unif_args(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a, const Type *const *b, uint32_t n);
/* The same walk, but a CONST_NEUTRAL term is assumed equal to a term of another
   kind: the answer to "could these two overlap", not to "are they equal"
   (rules.md H.2, G.5.3). unif_args stays strict. */
bool unif_args_possible(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a, const Type *const *b, uint32_t n);
const Type *unif_apply(Unifier *u, TyCtx *tc, const Type *t);           /* t under the current bindings */
bool unif_neutral_seen(const Unifier *u);                               /* a CONST_NEUTRAL pair was assumed to unify */

/* One-way: variables are the parameters of `owner` in pat; ty is concrete or has rigid parameters. Regions ignored. */
bool ty_match(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out);

/* B.5 for a generic bound function: unify fn_sig against op_sig with the parameters of `fn_owner` flexible and all
   others rigid; regions ignored (the lifetime half is the borrow checker's). true = the signatures agree; out binds fn_owner's params. */
bool sig_bind_generic(TyCtx *tc, const Type *op_sig, const Type *fn_sig, Decl fn_owner, Subst *out);

/* ---- internal: shared between tyops_unify.c, sigbind.c and dispatch ---- */

/* Writes the bindings of `owner`'s variables into out as Subst entries with
   the substitution already applied, so a caller never sees another variable.
   Used by sig_bind_generic and, from generics, by dispatch's full-tuple match. */
bool unif_bindings(Unifier *u, TyCtx *tc, Decl owner, Subst *out);
/* True when the unifier bound nothing at all (a pure comparison). */
bool unif_empty(const Unifier *u);

#endif
