#ifndef SC_SEMA_GEN_HIR_H
#define SC_SEMA_GEN_HIR_H

/* the bridge between the generics stage's requirement core and the merged sema/typeck HIR.

   tyops.h names a declaration `Decl` and a unit `Unit`, both `const void *`,
   so that the generics library (reqs_reg.c, sattab.c, orphan.c, coherence.c,
   dispatch.c, env.c, req_builtin.c, sat_host.c) never touches HIR and the
   unit tests can fake it with tests/unit/gfix.h. In the compiler the two
   handles are the resolver's `HirDef *` (the `HirItem` alias) and `HirUnit *` -- the
   same values `Type.decl` and the type checker's `SatHost` carry. This header is the one
   place that names that mapping, and the one place generics reads the resolver's HIR
   payloads directly: `HirGenerics`, `HirConstraint`, `as.req`, `as.sat`,
   `as.law`. Everything here is `static inline`; nothing links against it.

   What the merged sema HIR gives (src/sema/hir.h):
     - `HirGenerics { params (DK_TPARAM/DK_CPARAM/DK_LPARAM), where, nwhere }` on
       aggregate, function (incl. method, foreign fn), requirement, satisfaction
       and law items. A method's `as.fn.gen` is built from its type head's
       generics (hir_build_fn.c: build_generics(n->a->a)), which is what the generics stage's
       `Generics.nhead` counts; the method's OWN `T: type` parameters arrive as
       DK_TPARAM entries in `as.fn.params`, not in `as.fn.gen.params`;
     - `struct HirConstraint { req, args (HirTys), pos }`: `T: R` is already
       normalised to `R(T)`;
     - `as.req { gen, prereqs, ops, laws }`, `as.sat { gen, req, args, ops, laws }`,
       `as.law { gen, prop, mode }`.

   One sema asymmetry the generics stage's collect pass must know about: for a unit read from
   source, sema fills `as.sat.gen`, `as.sat.req`, `as.sat.args` and
   `as.law.prop` / `as.law.mode` (hir_build_item.c); `as.req.gen/ops/laws`,
   `as.sat.ops/laws` and `as.law.gen` are filled by the.sci reader
   (exports.c: fill_req/fill_law) when a declaration is imported, and stay
   empty for the unit being compiled.
   `genh_has_ast` says which case a declaration is: a source declaration has
   `HirDef.ast` (the parser's `Node`: NK_REQUIREMENT, NK_SATISFY, NK_LAW, NK_CONST,
   NK_SAT_LAW, NK_SAT_CONTRACT) and collect_* reads that; an imported one has
   no AST and carries the payloads instead. A DK_REQ_OP has no payload of its
   own in hir.h (only a name and its parent requirement); its signature is the
   NK_FN node in the requirement's AST, or absent when imported. */

#include <string.h>

#include "base.h"
#include "intern.h"
#include "sema/hir.h"
#include "sema/prelude.h"
#include "sema/reqs.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"

/* ---- the opaque handles ---- */

static inline const HirDef *genh_def(Decl d) { return d; }
static inline HirDef *genh_def_mut(Decl d) { return (HirDef *)d; }
static inline const HirUnit *genh_unit(Unit u) { return u; }
static inline Decl genh_decl(const HirDef *d) { return d; }
static inline Unit genh_unit_handle(const HirUnit *u) { return u; }
static inline Unit genh_decl_unit(const HirDef *d) { return d ? (Unit)d->unit : NULL; }

/* The DefClass of a declaration. DK_REQ_OP is DC_OTHER: hir.h gives it no
   `as.fn` payload, so nothing may read one. */
static inline DefClass genh_def_class(const HirDef *d) {
    if (!d) return DC_OTHER;
    switch (d->kind) {
    case DK_STRUCT: case DK_ENUM: case DK_UNION: return DC_ADT;
    case DK_ALIAS: return DC_ALIAS;
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: return DC_FN;
    case DK_REQ: return DC_REQ;
    case DK_SATISFY: return DC_SAT;
    default: return DC_OTHER;
    }
}

/* True for a declaration of the unit being compiled (it has an AST); false for
   a declaration built from a.sci record, whose payloads are filled instead. */
static inline bool genh_has_ast(const HirDef *d) { return d && d->ast != NULL; }

/* ---- generics and constraints ---- */

static inline const HirGenerics *genh_gen(const HirDef *d) {
    if (!d) return NULL;
    switch (d->kind) {
    case DK_STRUCT: case DK_UNION: return &d->as.agg.gen;
    case DK_ENUM: return &d->as.en.gen;
    case DK_ALIAS: return &d->as.alias.gen;
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: return &d->as.fn.gen;
    case DK_REQ: return &d->as.req.gen;
    case DK_SATISFY: return &d->as.sat.gen;
    case DK_LAW: return &d->as.law.gen;
    default: return NULL;
    }
}

/* The parameter declarations (DK_TPARAM/DK_CPARAM/DK_LPARAM) in declaration
   order, or NULL when the kind has none. */
static inline const HirDefs *genh_gparams(const HirDef *d) {
    const HirGenerics *g = genh_gen(d);

    return g ? &g->params : NULL;
}

/* True when the declaration has at least one generic parameter (the shared
   item_ty.c / unit.c test in tc.h). */
static inline bool genh_is_generic(const HirDef *d) {
    return hir_def_is_generic(d);
}

/* The `where` constraints of a declaration and how many. `n` may be NULL.
   Each is already a requirement applied to its arguments: `R(args...)`. */
static inline const struct HirConstraint *genh_where(const HirDef *d, uint32_t *n) {
    const HirGenerics *g = genh_gen(d);

    if (n) *n = g ? g->nwhere : 0;
    return g ? g->where : NULL;
}

static inline const HirDef *genh_constraint_req(const struct HirConstraint *c) {
    return c ? c->req : NULL;
}

static inline uint32_t genh_constraint_nargs(const struct HirConstraint *c) {
    return c ? c->args.n : 0;
}

/* ---- as.req / as.sat / as.law payloads ---- */

static inline bool genh_is_req(const HirDef *d) { return d && d->kind == DK_REQ; }
static inline bool genh_is_sat(const HirDef *d) { return d && d->kind == DK_SATISFY; }
static inline bool genh_is_law(const HirDef *d) { return d && d->kind == DK_LAW; }

/* Prerequisite predicates of requirement `d` (HirTys, a requirement applied to
   its arguments), filled on import; a source requirement keeps them in its AST. */
static inline const HirTys *genh_req_prereqs(const HirDef *d) {
    return genh_is_req(d) ? &d->as.req.prereqs : NULL;
}
static inline const HirDefs *genh_req_ops(const HirDef *d) {
    return genh_is_req(d) ? &d->as.req.ops : NULL;
}
static inline const HirDefs *genh_req_laws(const HirDef *d) {
    return genh_is_req(d) ? &d->as.req.laws : NULL;
}

static inline const HirDef *genh_sat_req(const HirDef *d) {
    return genh_is_sat(d) ? d->as.sat.req : NULL;
}
static inline const HirTys *genh_sat_args(const HirDef *d) {
    return genh_is_sat(d) ? &d->as.sat.args : NULL;
}
static inline const HirDefs *genh_sat_ops(const HirDef *d) {
    return genh_is_sat(d) ? &d->as.sat.ops : NULL;
}
static inline const HirDefs *genh_sat_laws(const HirDef *d) {
    return genh_is_sat(d) ? &d->as.sat.laws : NULL;
}

/* A law item: the proposition as AST (proof checks it), and its `by MODE` word as
   a Sym ("proof", "test", "assume", "check"; 0 when undischarged). */
static inline const Node *genh_law_prop(const HirDef *d) {
    return genh_is_law(d) ? d->as.law.prop : NULL;
}
static inline Sym genh_law_mode(const HirDef *d) {
    return genh_is_law(d) ? d->as.law.mode : 0;
}

/* The merged parser's mode words to the generics stage's LawMode. An absent or unknown word
   is LM_TEST: an undischarged law line is checked by testing (generics.md §4). */
static inline LawMode genh_law_mode_of(const Interner *in, Sym mode) {
    const char *w = mode && in ? intern_str(in, mode, NULL) : NULL;

    if (!w) return LM_TEST;
    if (strcmp(w, "proof") == 0) return LM_PROOF;
    if (strcmp(w, "assume") == 0) return LM_ASSUME;
    if (strcmp(w, "check") == 0) return LM_CHECK;
    return LM_TEST;
}

/* ---- the prelude and the unit graph (reconciled with sema) ---- */

/* The declaration of prelude requirement `k` in the prelude scope -- the table
   the resolver's wk_get(Sema*, WkId) reads. Unlike wk_get this never creates a DK_NONE
   stub: NULL means the prelude does not declare it, which is what
   req_bind_known's GenHost.wk contract asks for. It covers all 27 PreludeReq
   names, including the nine that have no WkId (Add Sub Mul Div Rem IndexRef
   IndexSet AsSliceMut AsStr). */
static inline HirDef *genh_prelude_decl(Sema *s, PreludeReq k) {
    const char *n;
    HirDef *d;

    if (!s || (unsigned)k >= (unsigned)PR__COUNT)
        return NULL;
    n = req_known_name(k);
    if (!n)
        return NULL;
    d = scope_member(prelude_scope(s), intern(s->in, n, strlen(n)));
    return d && d->kind != DK_NONE ? d : NULL;
}

/* Transitive imports. the resolver's modules.h:unit_imports(from, to) is the direct
   edge only; H.3 and the per-unit coherence argument ask for the closure, so
   generics walks the import graph here. `depth` bounds a malformed cyclic graph. */
static inline bool genh_unit_imports_walk(const HirUnit *from, const HirUnit *to, int depth) {
    uint32_t i;

    if (!from || !to || depth > 64)
        return false;
    if (from == to)
        return true;
    for (i = 0; i < from->nimports; i++) {
        const Module *m = from->imports[i].mod;

        if (m && m->unit && genh_unit_imports_walk(m->unit, to, depth + 1))
            return true;
    }
    return false;
}

static inline bool genh_unit_imports(const HirUnit *from, const HirUnit *to) {
    return genh_unit_imports_walk(from, to, 0);
}

/* ---- the stage entry of a session (gen_stage.c) ---- */

/* The `generics` SemaPlugin (gen_stage.c). Installed by cmd_check.c after
   typeck_plugin; its install creates the session's GenCtx and registers the
   TcGenHooks, the SatHost and the ParamOracle. */
extern const SemaPlugin generics_plugin;

/* Check one already-typed unit through the generics stage: gen_check_unit,
   then -- when asked -- the reqs and insts dumps to stdout. Returns the
   error count (0 continues). cmd_check.c calls this right after
   sema_check_unit. */
int stage_generics_unit(Sema *s, HirUnit *u, bool dump_reqs, bool dump_insts);

#endif
