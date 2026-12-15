#include <stdio.h>
#include <string.h>

#include "sema/gen_hir.h"

/* M4b B15: the bodies of generic definitions (Requirement 14, Requirement 16,
   generics.md §1, language.md §9.8, Q156).

   A generic function or method is checked **once** at its definition, with its
   type and `const` parameters abstract: the body may use only the operations
   its `where` constraints provide (through M3's `param_use` hook, B09), and an
   instantiation never reports a type or borrow error of the body.  There is
   therefore nothing to do per instantiation: this file never walks the
   instantiation table.

   What a body needs from M4 is its assumption environment, and that is what
   `gen_body_env` builds:

     - the definition's own `where` predicates and their prerequisite closure
       (`env_new`: `Hash(K)` implies `Eq(K)` and `PartialEq(K)`), and
     - the **implied bounds** of the type whose own definition this is (Q156):
       for a method of `S`, the `where` clause of `S(head parameters)`
       substituted with the method's leading `nhead` parameters; for a
       satisfaction whose first argument is `S(params)`, the `where` of that
       first argument (`env_add_implied`).  Implied bounds hold only there; an
       arbitrary generic function that names `S(T)` restates `S`'s constraint
       (B07's E505 says so).

   `gen_check_body` installs that environment (`tc_set_genv` for M3, whose
   SatHost and ParamOracle read it through `tc_genv`, and `gen_set_env` for
   M4's own callbacks), calls M3's `tc_check_fn_body` and then drains the
   well-formedness queue (`wf_drain`), so every type the body wrote was checked
   with this environment.  For a satisfaction the bound functions are checked
   in the satisfaction's environment; a body M3 already typed (a non-generic
   bound function) is skipped by `tc_check_fn_body`'s own state guard.

   The generic parameters are keyed in two ways across the seam: M4's
   collected records (the `Env` facts) name a parameter `(Generics owner,
   position in Generics.params)` (collect.h's rekeying), while M3's elaborated
   body types name it `(parameter declaration, index among its kind)`.  This
   file builds the environment in M4's keying, as `env_new` and
   `env_add_implied` expect; a consumer that compares a body type against an
   environment fact normalises (check_wf.c's `normalize_arg`, B09's hook). */

/* ---- the environment of one definition ---- */

/* The `Sat` of a satisfaction declaration, found through the table: the Sat
   table has no by-declaration index (a satisfaction is inserted by coh_add
   after collection, in its requirement's bucket). */
static const Sat *sat_for_decl(GenCtx *g, Decl d) {
    uint32_t r, i;

    if (!g || !d)
        return NULL;
    for (r = 1; r <= req_count(g); r++) {
        SatList l = sattab_of_req(g, r);

        for (i = 0; i < l.n; i++) {
            const Sat *s = sat_get(g, l.ids[i]);

            if (s && s->def == d)
                return s;
        }
    }
    return NULL;
}

/* The type head of a method: sig.c and exports.c fill `as.fn.self_ty`; a
   method whose head M2 did not record falls back to its parent declaration
   when that parent is a type. */
static const HirDef *method_head(const HirDef *hd) {
    if (!hd || hd->kind != DK_METHOD)
        return NULL;
    if (hd->as.fn.self_ty)
        return hd->as.fn.self_ty;
    if (hd->parent && (hd->parent->kind == DK_STRUCT || hd->parent->kind == DK_ENUM ||
                       hd->parent->kind == DK_UNION))
        return hd->parent;
    return NULL;
}

/* The implied bound of a method of `S`: the application `S(T0, ..., Tn)` whose
   arguments are the method's leading `nhead` parameters, in the method's own
   M4 keying, so that env_add_implied substitutes S's `where` with them. */
static void add_method_implied(GenCtx *g, Env *e, const HirDef *hd,
                               const Generics *gen) {
    const HirDef *head = method_head(hd);
    const Generics *sgen;
    const Type **targs = NULL;
    const ConstTerm **cargs = NULL;
    const Region **rargs = NULL;
    uint32_t nt = 0, nc = 0, nr = 0, nhead, k;
    const Type *app;

    if (!g || !g->tc || !e || !head || !gen)
        return;
    sgen = gen_of(g, genh_decl(head));
    if (!sgen || !sgen->nparams)
        return;                        /* S has no parameters: no implied bound */
    nhead = gen->nhead < gen->nparams ? gen->nhead : gen->nparams;
    targs = arena_alloc(g->ar, (size_t)sgen->nparams * sizeof *targs);
    cargs = arena_alloc(g->ar, (size_t)sgen->nparams * sizeof *cargs);
    rargs = arena_alloc(g->ar, (size_t)sgen->nparams * sizeof *rargs);
    for (k = 0; k < nhead && k < sgen->nparams; k++) {
        const GParam *mp = &gen->params[k];

        if (mp->kind != sgen->params[k].kind)
            break;                     /* the two lists no longer agree */
        switch (mp->kind) {
        case GP_TYPE:
            targs[nt++] = ty_param(g->tc, gen->owner, k);
            break;
        case GP_CONST:
            cargs[nc++] = cterm_param(g->tc, gen->owner, k);
            break;
        case GP_LIFETIME:
            rargs[nr++] = region_elided(g->tc);
            break;
        default:
            break;
        }
    }
    app = ty_adt(g->tc, genh_decl(head), targs, nt, rargs, nr, cargs, nc);
    env_add_implied(g, e, app);
}

Env *gen_body_env(GenCtx *g, Decl d) {
    const HirDef *hd = genh_def(d);
    const Generics *gen;
    Env *e;

    if (!g || !g->ar)
        return NULL;
    gen = gen_of(g, d);
    if (!hd)
        return env_new(g, gen);
    if (hd->kind == DK_SATISFY) {
        const Sat *sat = sat_for_decl(g, d);

        if (sat) {
            e = env_new(g, &sat->gen);
            /* Q156: a satisfaction whose first argument is S(params) has S's
               `where` clause implied (env_add_implied ignores a first
               argument that is not an application). */
            if (sat->nargs && sat->args && sat->args[0])
                env_add_implied(g, e, sat->args[0]);
            return e;
        }
    }
    e = env_new(g, gen);
    if (hd->kind == DK_METHOD)
        add_method_implied(g, e, hd, gen);
    return e;
}

const Env *env_of(GenCtx *g, Decl d) {
    return gen_body_env(g, d);
}

/* ---- the body pass ---- */

static uint32_t errors_now(GenCtx *g, Tc *tc) {
    if (g->dg)
        return (uint32_t)diags_count(g->dg, SEV_ERROR);
    return tc ? (uint32_t)tc->errors : 0;
}

/* One body, with `e` installed in both places M3 and M4 read the environment
   from, followed by the queued well-formedness checks of the types it wrote.
   `fn` is a DK_FN or DK_METHOD; tc_check_fn_body skips a body that is already
   done (the non-generic bound functions of a satisfaction, which M3's unit
   check typed). */
static uint32_t check_one(GenCtx *g, Tc *tc, HirDef *fn, const Env *e) {
    uint32_t before, errs = 0, after;
    void *genv0;
    const Env *curenv0;

    if (!fn || !fn->as.fn.body || (fn->flags & DF_FOREIGN))
        return 0;
    genv0 = tc_genv(tc);
    curenv0 = gen_env(g);
    before = errors_now(g, tc);
    tc_set_genv(tc, (void *)e);
    gen_set_env(g, e);
    tc_check_fn_body(tc, fn);
    after = errors_now(g, tc);
    if (after > before)
        errs += after - before;
    errs += wf_drain(g);
    tc_set_genv(tc, genv0);
    gen_set_env(g, curenv0);
    return errs;
}

uint32_t gen_check_body(GenCtx *g, Decl d) {
    const HirDef *hd = genh_def(d);
    const Generics *gen;
    Env *e;
    Tc *tc;
    uint32_t errs = 0, i;

    if (!g || !g->tc || !hd)
        return 0;
    tc = g->tcx;
    if (!tc)
        return 0;                      /* no checker state: the unit test library */
    /* Only definitions with generics have a body M3 left for M4; everything
       else was typed by sema_check_unit.  An instantiation is not a
       declaration and is never passed here. */
    gen = gen_of(g, d);
    if (!gen || gen->nparams == 0)
        return 0;
    if (hd->kind == DK_FN || hd->kind == DK_METHOD) {
        e = gen_body_env(g, d);
        return check_one(g, tc, genh_def_mut(d), e);
    }
    if (hd->kind == DK_SATISFY) {
        const Sat *sat = sat_for_decl(g, d);

        if (!sat)
            return 0;
        e = gen_body_env(g, d);
        for (i = 0; i < sat->nbinds; i++) {
            HirDef *fn = (HirDef *)genh_def(sat->binds[i].fn);

            errs += check_one(g, tc, fn, e);
        }
        return errs;
    }
    return 0;
}

uint32_t gen_check_bodies_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    uint32_t errs = 0, i;

    if (!g || !g->tc || !hu)
        return 0;
    for (i = 0; i < hu->items.n; i++) {
        const HirDef *d = hu->items.v[i];
        DefKind k;

        if (!d)
            continue;
        k = d->kind;
        if (k != DK_FN && k != DK_METHOD && k != DK_SATISFY)
            continue;
        errs += gen_check_body(g, genh_decl(d));
    }
    return errs;
}
