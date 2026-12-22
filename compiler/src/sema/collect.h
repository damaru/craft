#ifndef SC_SEMA_COLLECT_H
#define SC_SEMA_COLLECT_H

/* generics -the shared helpers of the three collect passes
   (collect_gen.c, collect_req.c, collect_sat.c).

   The three passes are the only readers of the resolver's HIR/AST that fill the generics stage's
   records (`Generics`, `Req`, `Sat`). Two jobs are common to all of them:

   1. **Rekeying a type.**  generics keys a type or const parameter by
      `(owner decl, index in Generics.params)` (`Subst`, `ty_apply`,
      `unif_args`, `env_add_implied`), and its unit fixture builds parameters
      with `ty_param(tctx, owner, idx)`. the type checker's elaborator (`ty_elab`) instead
      records the *parameter's* `HirDef` in `Type.decl` (and its per-kind
      position in `Type.idx`), because that is what its own `ty_param_index`
      recovers. `collect_rekey` translates an elaborated type (and its const
      terms) from the type checker's key to the generics stage's: for every `CollectPK` entry the type or
      term keyed by the parameter declaration `def` becomes
      `ty_param(tc, owner, idx)` / `cterm_param(tc, owner, idx)`. Nothing is
      rewritten in place: the result is a new interned `Type`. The one thing
      that cannot be rekeyed are composite `CONST_NEUTRAL` normal forms
      (`[N - 1]T`), whose polynomial lives in the type checker's opaque side table; a
      neutral term is kept as elaborated (documented limitation, no diagnostic).

   2. **Reading source syntax.**  For the unit being compiled sema leaves the
      generics, `where` clauses and members of `requirement`, `satisfy` and
      `type` alias items unbuilt (`gen_hir.h` records the asymmetry); the AST
      is authoritative. `collect_ast_generics`, `collect_ast_where` and
      `collect_ast_type` read those nodes: they declare synthetic parameter
      `HirDef`s for the AST's `NK_GPARAM`s in a fresh `HirScope` (so that
      `hir_type`/`resolve_path` can resolve `T` to a parameter), build the
      `GParam`/`CollectPK` entries, and elaborate a type node through
      `hir_type` + `ty_elab` + `collect_rekey`. Imported declarations have no
      AST; their `HirGenerics` carry constraints as `HirTy`s and
      `collect_hir_where` reads those. */

#include "sema/gen_hir.h"

/* One typeck-keyed parameter to generics-keyed: a `TY_PARAM`/`CONST_PARAM` whose decl
   is `def` becomes `(owner, idx)`. `idx` is the parameter's position in the
   `Generics.params` list it belongs to (the generics stage's one index space for all three
   parameter kinds). */
typedef struct CollectPK { const HirDef *def; Decl owner; uint32_t idx; } CollectPK;

/* collect_req.c: the ReqId of `req_decl`, collecting the requirement (and its
   prerequisites) on demand from its unit's AST, or from its HIR record when
   it was imported. 0 when `req_decl` is not a requirement declaration. */
ReqId gen_collect_req(GenCtx *g, Decl req_decl);

/* Rewrites the parameter keys of an elaborated type (see the note above).
   Returns `t` itself when nothing matched. */
const Type *collect_rekey(GenCtx *g, const Type *t, const CollectPK *pk, uint32_t npk);

/* Elaborates one AST type node in `sc` (a fresh scope whose parameters were
   declared by `collect_ast_generics` or an item's own parameter list) through
   the type checker's `ty_elab` and rekeys it. NULL when the node is absent or typeck could not
   allocate. */
const Type *collect_ast_type(GenCtx *g, Sema *s, HirScope *sc, const Node *node,
                             const CollectPK *pk, uint32_t npk, TypeofCx cx);

/* A `NK_GENERICS` node of a source item: declares one synthetic parameter
   `HirDef` per `NK_GPARAM` in `sc`, appends the `GParam`s to `*gps`/`*ngps`
   and the matching `CollectPK` entries (owner `owner`, index = the
   parameter's position in the appended list) to `*pk`/`*npk`. A const
   parameter's `cty` is elaborated once every parameter is in scope; a
   lifetime parameter's `outlives` records the index of each lifetime named in
   its `+ b` bounds. */
void collect_ast_generics(GenCtx *g, Sema *s, HirScope *sc, Decl owner,
                          const Node *gen, GParam **gps, uint32_t *ngps,
                          CollectPK **pk, uint32_t *npk);

/* Fills `outlives` of the lifetime parameters of `gps[0..n)` from the
   parallel AST `NK_GENERICS` parameter list `gn[0..n)` (NULL for an item with
   no AST, or a list of the wrong length). An outlives index is a position in
   `gps` itself. */
void collect_outlives(GenCtx *g, const Node *const *gn, uint32_t n, GParam *gps);

/* One source `NK_WHERE`: appends one `Pred` per `NK_CONSTRAINT` whose leading
   path resolves to a requirement declaration (collected on demand with
   `gen_collect_req`). A constraint whose path does not resolve, or resolves
   to something that is not a requirement, is skipped here: sema/typeck report the
   unresolved name and 's declaration rules report the non-requirement. */
void collect_ast_where(GenCtx *g, Sema *s, HirScope *sc, const Node *where,
                       const CollectPK *pk, uint32_t npk, Pred **preds, uint32_t *npreds);

/* The `where` of an imported declaration: one `Pred` per `HirConstraint`. */
void collect_hir_where(GenCtx *g, const HirGenerics *hg, const CollectPK *pk, uint32_t npk,
                       Pred **preds, uint32_t *npreds);

/* True when a source parameter node is written `x: lifetime` (parser parses a
   lifetime parameter of a parameter list this way: an `NK_PARAM` whose type
   node is the path `lifetime`). */
bool collect_is_lifetime_param(Sema *s, const Node *param);

/* A fresh child scope of `parent` for an item's parameters. */
HirScope *collect_scope(Sema *s, HirScope *parent);

/* The `GenCtx`'s checker state and issuing unit, or NULL when the session has
   no typer (a plugin installed too early, or a unit test). */
Tc *collect_tc(GenCtx *g);
Sema *collect_sema(GenCtx *g);

/* Collected `where` of a source item, shared by the passes. */
void collect_pred_push(GenCtx *g, Pred **preds, uint32_t *npreds, const Pred *p);

#endif
