#include <stdio.h>
#include <string.h>

#include "sema/collect.h"
#include "sema/gen_hir.h"

/* the bodies of generic definitions (Requirement 14, Requirement 16,
   generics.md §1, language.md §9.8, Q156).

   A generic function or method is checked **once** at its definition, with its
   type and `const` parameters abstract: the body may use only the operations
   its `where` constraints provide (through the type checker's `param_use` hook), and an
   instantiation never reports a type or borrow error of the body. There is
   therefore nothing to do per instantiation: this file never walks the
   instantiation table.

   What a body needs from generics is its assumption environment, and that is what
   `gen_body_env` builds:

     - the definition's own `where` predicates and their prerequisite closure
       (`env_new`: `Hash(K)` implies `Eq(K)` and `PartialEq(K)`), and
    - the **implied bounds** of the type whose own definition this is (Q156):
      for a method of `S`, the `where` clause of `S(head parameters)`
      substituted with the method's leading `nhead` parameters; for a
      implementation whose first argument is `S(params)`, the `where` of that
      first argument (`env_add_implied`); and - - every type
      constructor application `S(args...)` in a function's or method's
      parameter or return types, recursively through type arguments and the
      constructors that wrap them (`env_add_implied_type`), so a generic
      function that merely accepts `&Map(K, i32)` gets `Hash(K)` and `Eq(K)`
      without restating them.

   `gen_check_body` installs that environment (`tc_set_genv` for typeck, whose
   SatHost and ParamOracle read it through `tc_genv`, and `gen_set_env` for
   the generics stage's own callbacks), calls the type checker's `tc_check_fn_body` and then drains the
   well-formedness queue (`wf_drain`), so every type the body wrote was checked
   with this environment. For an implementation the bound functions are checked
   in the implementation's environment; a body typeck already typed (a non-generic
   bound function) is skipped by `tc_check_fn_body`'s own state guard.

   The generic parameters are keyed in two ways across the seam: the generics stage's
   collected records (the `Env` facts) name a parameter `(Generics owner,
   position in Generics.params)` (collect.h's rekeying), while the type checker's elaborated
   body types name it `(parameter declaration, index among its kind)`. This
   file builds the environment in the generics stage's keying, as `env_new` and
   `env_add_implied` expect; a consumer that compares a body type against an
   environment fact normalises (check_wf.c's `normalize_arg`, 's hook). */

/* ---- the environment of one definition ---- */

/* The `Sat` of an implementation declaration, found through the table: the Sat
   table has no by-declaration index (an implementation is inserted by coh_add
   after collection, in its protocol's bucket). */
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
   method whose head sema did not record falls back to its parent declaration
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

/* The implied bound of a method of `S`: the application `S(T0,..., Tn)` whose
   arguments are the method's leading `nhead` parameters, in the method's own
   generics keying, so that env_add_implied substitutes S's `where` with them. */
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

/* The CollectPK mapping a declaration's parameter declarations (the type checker's key) to
   (declaration, index in its generics `Generics`): the HirGenerics parameters
   first, then the type/const/lifetime parameters written in the function's
   own parameter list. Built the same way collect_gen.c builds the
   `Generics` (check_sat.c's fn_pk is the same table). */
static uint32_t fn_pk(GenCtx *g, const HirDef *fd, const CollectPK **out) {
    const HirGenerics *hg = genh_gen(fd);
    uint32_t n, no = 0, i, k = 0;
    CollectPK *pk;

    *out = NULL;
    if (!fd)
        return 0;
    n = hg ? hg->params.n : 0;
    if (fd->kind == DK_FN || fd->kind == DK_CTFN || fd->kind == DK_METHOD ||
        fd->kind == DK_FOREIGN_FN) {
        for (i = 0; i < fd->as.fn.params.n; i++) {
            DefKind dk = fd->as.fn.params.v[i] ? fd->as.fn.params.v[i]->kind : DK_NONE;

            if (dk == DK_TPARAM || dk == DK_CPARAM || dk == DK_LPARAM)
                no++;
        }
    }
    if (!n && !no)
        return 0;
    pk = arena_alloc(g->ar, (size_t)(n + no) * sizeof *pk);
    for (i = 0; i < n; i++) {
        pk[k].def = hg->params.v[i];
        pk[k].owner = genh_decl(fd);
        pk[k].idx = k;
        k++;
    }
    if (fd->kind == DK_FN || fd->kind == DK_CTFN || fd->kind == DK_METHOD ||
        fd->kind == DK_FOREIGN_FN) {
        for (i = 0; i < fd->as.fn.params.n; i++) {
            const HirDef *p = fd->as.fn.params.v[i];
            DefKind dk = p ? p->kind : DK_NONE;

            if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
                continue;
            pk[k].def = p;
            pk[k].owner = genh_decl(fd);
            pk[k].idx = k;
            k++;
        }
    }
    *out = pk;
    return k;
}

/* Q156: the implied bounds a function's or method's signature
   contributes: every type constructor application `S(args...)` in its
   parameter or return types, walked recursively through type arguments and
   the wrapping constructors (`ref(a, S(T))`, `[]S(T)`, tuples, function
   types, `dyn_ref`). The walked types are rekeyed into the declaration's generics
   keying (owner = the declaration, position in its `Generics`) so the
   implied facts compare with the elaborated body types' normalized
   parameters (check_wf.c's normalize_arg, op_lookup.c's normalize_param). */
static void add_sig_implied(GenCtx *g, Env *e, const HirDef *hd) {
    const CollectPK *pk = NULL;
    uint32_t npk, i;
    bool any = false;

    if (!g || !e || !hd)
        return;
    npk = fn_pk(g, hd, &pk);
    if (hd->ty && hd->ty->kind == TY_FN) {
        const Type *ft = npk ? collect_rekey(g, hd->ty, pk, npk) : hd->ty;

        env_add_implied_type(g, e, ft);
        return;
    }
    for (i = 0; i < hd->as.fn.params.n; i++) {
        const HirDef *p = hd->as.fn.params.v[i];
        const HirTy *pt;
        const Type *ty;

        if (!p || p->kind != DK_PARAM)
            continue;
        pt = p->as.local.ty;
        ty = p->ty ? p->ty : (pt ? pt->ty : NULL);
        if (!ty)
            continue;
        env_add_implied_type(g, e, npk ? collect_rekey(g, ty, pk, npk) : ty);
        any = true;
    }
    if (hd->as.fn.ret && hd->as.fn.ret->ty) {
        const Type *ty = hd->as.fn.ret->ty;

        env_add_implied_type(g, e, npk ? collect_rekey(g, ty, pk, npk) : ty);
        any = true;
    }
    (void)any;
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
            /* Q156: an implementation whose first argument is S(params) has S's
               `where` clause implied, transitively through its arguments
               (env_add_implied_type ignores a first argument that is not an
               application). */
            if (sat->nargs && sat->args && sat->args[0])
                env_add_implied_type(g, e, sat->args[0]);
            return e;
        }
    }
    e = env_new(g, gen);
    if (hd->kind == DK_METHOD)
        add_method_implied(g, e, hd, gen);
    if (hd->kind == DK_FN || hd->kind == DK_METHOD)
        add_sig_implied(g, e, hd);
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

/* One body, with `e` installed in both places typeck and generics read the environment
   from, followed by the queued well-formedness checks of the types it wrote.
   `fn` is a DK_FN or DK_METHOD; tc_check_fn_body skips a body that is already
   done (the non-generic bound functions of an implementation, which the type checker's unit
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
    /* Only definitions with generics have a body typeck left for generics; everything
       else was typed by sema_check_unit. An instantiation is not a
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
