#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "hash.h"
#include "sema/gen_hir.h"
#include "sema/tc_chain.h"
#include "sema/infer.h"
#include "sema/tc.h"

/* calls of generics (Requirement 16, Requirement 18,
   type-inference.md §2, Q109).

   `gcall_open` prepares one call of a generic function or method. The call's
   type and `const` arguments are all explicit or all inferred (Q109):

     - a partial list is E309 ("some but not all of its type and constant
       arguments"), a list longer than the parameters is E300;
     - an explicit lifetime argument is E308 (borrow-checker.md §10.6: a call
       never passes lifetimes; provisional code by decision), and an
       explicit argument whose kind does not match its parameter is E308;
     - an omitted `T: type` is a fresh inference variable from `infer_fresh`
       (an untracked `ty_var` when no `Infer` is active), and an omitted
       `const n` is a neutral const term the instantiation key can carry.

   `gcall_open` binds both keyings of a parameter in `GCall.sb`: the generics stage's
   `(generics owner, position in Generics.params)` for the collected `where`
   predicates, and the type checker's `(parameter declaration, index among its kind)` for the
   signature types `ty_elab` elaborated. A method's leading `nhead` parameters
   belong to its type head and come from the receiver's type, not from the
   call's explicit list; they are bound like inferred arguments so the
   receiver's unification solves them.

   A method's own parameters are keyed `(param def, 0)` by the type checker's elaboration
   (`ty_param_index` finds a method's own parameter only in its type head's
   generic list, which does not contain it); binding both the per-kind index
   and 0 covers either answer.

   `gcall_close` substitutes each `where` predicate with `GCall.sb`, zonks the
   result and checks it: concrete arguments through `req_resolve` (a failure
   is `diag_unsat`'s E505, with the generic's definition and the call site),
   abstract arguments through `env_has` (the definition's environment, with
   the same keying fallback `check_wf.c` uses). A predicate that still holds
   an inference variable is deferred to 's OB_REQ handler (solve_req.c),
   which re-solves it at the fixed point; a predicate with an error argument
   reports nothing here. When every argument is known the
   instantiation is interned with `inst_intern` (erased type arguments and
   const arguments; Requirement 18).

   `gcall_inferred_e305` is the call-site half of the plain-value restriction
   on inferred private functions (type-inference.md §2, Q100): a parameter or
   result the definition omitted, or wrote as a whole-type hole, that this
   instantiation solves to a borrow, `own`, `ptr`, `gc`, slice, `str`, trait
   object or function type is E305 at the call. the type checker's `sig_finish` reports the
   same rule at the definition for a variable the body already solved. */

/* ---- small helpers ---- */

static const char *callee_name(GenCtx *g, Decl d) {
    const HirDef *hd = genh_def(d);
    Sym s = 0;

    if (!g || !g->tc)
        return "?";
    if (hd && hd->name)
        s = hd->name;
    else if (g->host.decl_name)
        s = g->host.decl_name(g->host.ud, d);
    return s ? tyctx_sym_str(g->tc, s) : "?";
}

static bool fn_kind(DefKind k) {
    return k == DK_FN || k == DK_CTFN || k == DK_METHOD || k == DK_FOREIGN_FN;
}

static bool has_err(const Type *t) {
    t = ty_prune(t);
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR) != 0);
}

static bool has_var(const Type *t) {
    t = ty_prune(t);
    return t && (t->kind == TY_VAR || (t->flags & TF_HAS_VAR) != 0);
}

/* A fresh inference variable for an omitted `T: type`. Outside a body (no
   Infer; unit tests) the variable is not tracked by inference, but the call
   still gets a distinct type rather than a shared placeholder. */
static const Type *fresh_type_var(GenCtx *g, Pos at) {
    Infer *in = g->tcx ? g->tcx->infer : NULL;

    if (in)
        return infer_fresh(in, VK_GENERAL, at, false);
    return g->tc ? ty_var(g->tc, VK_GENERAL, at, false) : NULL;
}

/* An omitted `const` parameter. types.h has no const inference variable: a
   ConstTerm is a value, a parameter or a neutral term, and the unifier binds
   only a parameter (`tyops_unify.c`). The placeholder is therefore a neutral
   term whose hash names the call site and the parameter, which keeps two
   calls' instantiation keys apart; it is not unified with a caller's `[N]T`
   (documented in the generics report, not a diagnostic: the call is well-formed,
   only const inference from a value argument is not implemented yet). */
static const ConstTerm *fresh_const_term(GenCtx *g, Decl callee, uint32_t idx, Pos at) {
    (void)callee;
    (void)idx;
    (void)at;
    if (!g->tc)
        return NULL;
    /* A bindable const inference variable: unification against a receiver or
       value-argument type fills it (Q205, e.g. a method head `const R`). */
    return cterm_var(g->tc);
}

/* The typeck per-kind index of a parameter declaration. It mirrors
   `ty_param_index`: the head parameters in `as.fn.gen.params` first, then a
   function's or method's own `T: type` / `const` / lifetime parameters in
   `as.fn.params`, counting only parameters of the same kind. */
static uint32_t m3_param_index(const HirDef *hd, const HirDef *def, DefKind kind) {
    const HirDefs *hp = hd ? genh_gparams(hd) : NULL;
    uint32_t i, j, k = 0;

    if (!def)
        return 0;
    if (hp) {
        for (i = 0; i < hp->n; i++) {
            if (hp->v[i] == def)
                return k;
            if (hp->v[i] && hp->v[i]->kind == kind)
                k++;
        }
    }
    if (hd && fn_kind(hd->kind)) {
        for (i = 0; i < hd->as.fn.params.n; i++) {
            const HirDef *v = hd->as.fn.params.v[i];
            bool dup = false;

            if (!v)
                continue;
            for (j = 0; hp && j < hp->n; j++)
                if (hp->v[j] == v) {
                    dup = true;
                    break;
                }
            if (dup)
                continue;
            if (v == def)
                return k;
            if (v->kind == kind)
                k++;
        }
    }
    return 0;
}

/* The parameter declarations of `gen->params` in order: the head list sema built
   (hg->params) first, then a method's own TPARAM/CPARAM/LPARAM entries of
   `as.fn.params` (collect_gen.c's layout). NULL entries where a declaration
   could not be recovered (an imported or synthesized list). */
static const HirDef **gen_param_defs(GenCtx *g, Decl callee, const Generics *gen) {
    const HirDef *hd = genh_def(callee);
    const HirDefs *hp = hd ? genh_gparams(hd) : NULL;
    uint32_t nh = hp ? hp->n : 0;
    const HirDef **defs;
    uint32_t i, k;

    if (!gen || !gen->nparams)
        return NULL;
    defs = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *defs);
    memset(defs, 0, (size_t)gen->nparams * sizeof *defs);
    for (i = 0; i < nh && i < gen->nparams; i++)
        defs[i] = hp->v[i];
    k = nh;
    if (hd && fn_kind(hd->kind)) {
        for (i = 0; i < hd->as.fn.params.n && k < gen->nparams; i++) {
            const HirDef *p = hd->as.fn.params.v[i];
            DefKind dk = p ? p->kind : DK_NONE;

            if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
                continue;
            defs[k++] = p;
        }
    }
    return defs;
}

/* ---- gcall_open ---- */

bool gcall_open(GenCtx *g, GCall *c, Decl callee, const Generics *gen,
                const TyArg *explicit_args, uint32_t n, Pos at) {
    const HirDef *hd;
    const HirDef **defs;
    const char *name;
    uint32_t first_explicit, own_n = 0, nexp = 0, i, ai, argno;
    bool ok = true;

    if (!c)
        return false;
    memset(c, 0, sizeof *c);
    c->callee = callee;
    c->gen = gen;
    if (g && g->ar)
        subst_init(&c->sb, g->ar);
    if (!g || !g->tc)
        return false;
    hd = genh_def(callee);
    name = callee_name(g, callee);

    /* An explicit lifetime argument at a call is E308 (borrow-checker.md
       §10.6): lifetimes are always inferred. It consumes no parameter
       position. */
    for (i = 0; i < n; i++) {
        const TyArg *a = explicit_args ? &explicit_args[i] : NULL;

        if (!a || a->k != TA_REGION)
            continue;
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_308, at,
                           "an explicit lifetime argument is not allowed at a call to `%s`: "
                           "lifetimes are inferred", name);
        ok = false;
    }

    if (!gen || gen->nparams == 0) {
        if (n == 0) {
            c->inferred = true;
            return ok;
        }
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_300, at,
                           "`%s` is not generic and takes no type or constant arguments", name);
        return false;
    }

    for (i = 0; i < n; i++) {
        const TyArg *a = explicit_args ? &explicit_args[i] : NULL;

        if (a && a->k != TA_REGION)
            nexp++;
    }

    /* A method's leading `nhead` parameters belong to its type head; a plain
       function's parameters are all its own. */
    first_explicit = (hd && hd->kind == DK_METHOD) ? gen->nhead : 0;
    if (first_explicit > gen->nparams)
        first_explicit = gen->nparams;
    for (i = first_explicit; i < gen->nparams; i++)
        if (gen->params[i].kind != GP_LIFETIME)
            own_n++;

    if (nexp == 0) {
        c->inferred = true;
    } else {
        c->nexplicit = nexp;
        c->inferred = false;
        if (nexp < own_n) {
            if (g->dg)
                (void)diag_add(g->dg, SEV_ERROR, E_309, at,
                    "`%s` takes %u type and constant argument%s; give all of them or none "
                    "(got %u)", name, (unsigned)own_n, own_n == 1 ? "" : "s",
                    (unsigned)nexp);
            ok = false;
        } else if (nexp > own_n) {
            if (g->dg)
                (void)diag_add(g->dg, SEV_ERROR, E_300, at,
                    "`%s` takes %u type and constant argument%s, got %u", name,
                    (unsigned)own_n, own_n == 1 ? "" : "s", (unsigned)nexp);
            ok = false;
        }
    }

    defs = gen_param_defs(g, callee, gen);
    ai = 0;
    argno = 0;
    for (i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];
        const TyArg *a = NULL;
        TyArg v;
        const HirDef *pdef = defs ? defs[i] : NULL;
        DefKind dk = p->kind == GP_CONST ? DK_CPARAM
                   : p->kind == GP_LIFETIME ? DK_LPARAM : DK_TPARAM;
        bool own = i >= first_explicit;

        memset(&v, 0, sizeof v);
        if (p->kind == GP_LIFETIME) {
            /* A lifetime parameter of the callee is never passed; bind its
               named region to the elided region so a substituted signature
               carries no named lifetime of the callee. */
            uint32_t kidx = m3_param_index(hd, pdef, DK_LPARAM);
            const Region *from = region_named(g->tc, p->name, kidx);
            const Region *to = region_elided(g->tc);

            subst_bind_rg(&c->sb, from, to);
            if (kidx != 0)
                subst_bind_rg(&c->sb, region_named(g->tc, p->name, 0), to);
            continue;
        }
        if (own) {
            while (ai < n && explicit_args && explicit_args[ai].k == TA_REGION)
                ai++;
            if (ai < n)
                a = explicit_args ? &explicit_args[ai++] : NULL;
        }
        if (a)
            argno++;
        if (p->kind == GP_TYPE) {
            v.k = TA_TYPE;
            if (a) {
                if (a->k != TA_TYPE || !a->ty) {
                    if (g->dg)
                        (void)diag_add(g->dg, SEV_ERROR, E_308, at,
                                       "argument %u of `%s` must be a type",
                                       (unsigned)argno, name);
                    ok = false;
                    v.ty = ty_err(g->tc);
                } else {
                    v.ty = a->ty;
                }
            } else {
                v.ty = fresh_type_var(g, at);
            }
        } else if (p->kind == GP_CONST) {
            v.k = TA_TERM;
            if (a) {
                if (a->k != TA_TERM || !a->term) {
                    if (g->dg)
                        (void)diag_add(g->dg, SEV_ERROR, E_308, at,
                                       "argument %u of `%s` must be a constant",
                                       (unsigned)argno, name);
                    ok = false;
                    v.term = cterm_val(g->tc, 0);
                } else {
                    v.term = a->term;
                }
            } else {
                v.term = fresh_const_term(g, callee, i, at);
            }
        } else {
            continue;
        }
        subst_bind(&c->sb, gen->owner, i, v);
        if (pdef) {
            uint32_t kidx = m3_param_index(hd, pdef, dk);

            subst_bind(&c->sb, genh_decl(pdef), kidx, v);
            if (kidx != 0)
                subst_bind(&c->sb, genh_decl(pdef), 0, v);
        }
    }
    return ok;
}

/* MD-1: bind a method's head parameters from a type-application receiver.
   The applied type `Vec(usize)` is a TY_ADT whose type, lifetime and const
   arguments are in the type declaration's parameter order; gcall_open bound
   the head parameters to fresh variables (they belong to the type head, not
   to the call's explicit argument list), so overwrite those bindings with the
   applied arguments, keyed both by Generics.owner and by the typeck parameter
   declaration like every other gcall binding. */
bool gcall_apply_head(GenCtx *g, Subst *sb, Decl callee, const Generics *gen,
                      const Type *head_ty, Pos at) {
    const HirDef *hd;
    const HirDef **defs;
    const Type *ht;
    uint32_t i, ti = 0, ri = 0, ci = 0;

    (void)at;
    if (!g || !g->tc || !sb || !gen || !gen->nhead)
        return true;
    ht = head_ty ? ty_prune(head_ty) : NULL;
    if (!ht || ht->kind != TY_ADT)
        return true;
    hd = genh_def(callee);
    defs = gen_param_defs(g, callee, gen);
    for (i = 0; i < gen->nhead && i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];
        const HirDef *pdef = defs ? defs[i] : NULL;
        TyArg v;

        memset(&v, 0, sizeof v);
        if (p->kind == GP_LIFETIME) {
            const Region *to = ri < ht->nrg && ht->rgs ? ht->rgs[ri] : NULL;
            uint32_t kidx = pdef ? m3_param_index(hd, pdef, DK_LPARAM) : 0;

            ri++;
            if (!to)
                to = region_elided(g->tc);
            subst_bind_rg(sb, region_named(g->tc, p->name, kidx), to);
            continue;
        }
        if (p->kind == GP_CONST) {
            v.k = TA_TERM;
            v.term = ci < ht->nct && ht->cargs ? ht->cargs[ci] : NULL;
            ci++;
        } else {
            v.k = TA_TYPE;
            v.ty = ti < ht->n ? ht->kids[ti] : NULL;
            ti++;
        }
        /* gcall_open made a fresh inference variable for a head
           parameter; bind it to the applied argument so it does not remain
           an unresolved variable at the end of inference. */
        {
            const TyArg *old = subst_get(sb, gen->owner, i);

            if (old && old->k == TA_TYPE && old->ty && ty_prune(old->ty)->kind == TY_VAR) {
                const Type *nt = p->kind == GP_CONST ? NULL : v.ty;

                if (nt && g->tcx)
                    (void)tc_unify((Tc *)g->tcx, old->ty, nt,
                                   (InferOrigin){ at, "type application" });
            }
        }
        subst_bind(sb, gen->owner, i, v);
        if (pdef) {
            DefKind dk = p->kind == GP_CONST ? DK_CPARAM : DK_TPARAM;
            uint32_t kidx = m3_param_index(hd, pdef, dk);

            subst_bind(sb, genh_decl(pdef), kidx, v);
            if (kidx != 0)
                subst_bind(sb, genh_decl(pdef), 0, v);
        }
    }
    return true;
}

/* ---- gcall_close ---- */

/* The environment facts built by collect key a parameter in the generics stage's owner form,
   while a substituted signature carries the type checker's parameter-declaration key. The
   fallback is `check_wf.c`'s normalize_arg: compare the predicate in the
   environment's own keying. */
static const Type *normalize_arg(GenCtx *g, const Env *e, const Type *t) {
    const Generics *gen;
    const Type **ty = NULL;
    const ConstTerm **ct = NULL;
    uint32_t nty = 0, nct = 0, i;
    TySubst sub;

    if (!e || !e->gen || !e->gen->nparams || !t)
        return t;
    gen = e->gen;
    ty = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *ty);
    ct = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *ct);
    for (i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];

        if (p->kind == GP_TYPE)
            ty[nty++] = ty_param(g->tc, gen->owner, i);
        else if (p->kind == GP_CONST)
            ct[nct++] = cterm_param(g->tc, gen->owner, i);
    }
    memset(&sub, 0, sizeof sub);
    sub.types = ty;
    sub.ntypes = nty;
    sub.consts = ct;
    sub.nconsts = nct;
    return ty_subst(g->tc, t, &sub);
}

static bool env_holds(GenCtx *g, const Env *e, ReqId req, const Type *const *args,
                      uint32_t nargs) {
    bool ok = env_has(g, e, req, args, nargs);
    const Type *norm[8];
    const Type **np = norm;
    bool all = true;
    uint32_t j;

    if (ok || !e || !e->gen || !e->gen->nparams)
        return ok;
    if (nargs > 8)
        np = arena_alloc(g->ar, (size_t)nargs * sizeof *np);
    for (j = 0; j < nargs; j++) {
        np[j] = normalize_arg(g, e, args[j]);
        if (np[j] != args[j])
            all = false;
    }
    if (all)
        return false;
    return env_has(g, e, req, np, nargs);
}

/* E505 for one failed `where` predicate of a call: the diagnostic names the
   requirement and its arguments at the call site, and the notes name the
   generic's definition and the clause (Requirement 16, rules.md H.4/H.7).
   `res` is the concrete resolution, or NULL for an abstract argument that the
   definition's environment does not hold. */
static uint32_t call_e505(GenCtx *g, const char *name, Pos def_at, Pos call_at,
                          const Pred *sp, const Resolution *res) {
    char why[256];
    DiagId id;
    uint32_t added;

    snprintf(why, sizeof why, "required by the `where` clause of `%s`", name);
    if (res) {
        added = diag_unsat(g, call_at, res, sp->req, (const Type *const *)sp->args, sp->nargs,
                           why);
        if (!added)
            added = 1;                /* nowhere to write the diagnostic: still a failure */
        else if (g->dg) {
            id = diag_last(g->dg);
            if (id != DIAG_NONE) {
                diag_note(g->dg, id, sp->at, "required by the `where` clause of `%s`", name);
                diag_note(g->dg, id, def_at, "`%s` is declared here", name);
            }
        }
        return added;
    }
    if (g->dg) {
        const char *what = gen_fmt_pred(g, sp);

        id = diag_add(g->dg, SEV_ERROR, E_505, call_at,
                      "no satisfaction of %s: `%s` requires it", what, name);
        diag_note(g->dg, id, sp->at, "required by the `where` clause of `%s`", name);
        diag_note(g->dg, id, def_at, "`%s` is declared here", name);
    }
    return 1;
}

uint32_t gcall_close(GenCtx *g, const Env *e, GCall *c, Pos call_at) {
    const Generics *gen;
    const HirDef *hd;
    const char *name;
    Pos def_at;
    uint32_t errs = 0, i, j;

    if (!g || !g->tc || !c || !c->gen)
        return 0;
    gen = c->gen;
    hd = genh_def(c->callee ? c->callee : gen->owner);
    name = callee_name(g, c->callee ? c->callee : gen->owner);
    def_at = hd ? hd->pos : call_at;

    for (i = 0; i < gen->nwhere; i++) {
        const Pred *p = &gen->where[i];
        Pred sp;
        const Type *small[8];
        const Type **ap = small;
        bool bad_err = false, has_unknown = false, any_param = false;
        uint32_t nargs = p->nargs;

        if (!p->req)
            continue;
        if (nargs > 8)
            ap = arena_alloc(g->ar, (size_t)nargs * sizeof *ap);
        sp.req = p->req;
        sp.nargs = nargs;
        sp.at = p->at;
        sp.args = ap;
        for (j = 0; j < nargs; j++) {
            const Type *a = p->args && p->args[j] ? p->args[j] : NULL;

            if (a)
                a = ty_apply(g->tc, a, &c->sb);
            if (a)
                a = ty_zonk(g->tc, a);
            ap[j] = a;
            if (!a || has_err(a))
                bad_err = true;
            else if (has_var(a))
                has_unknown = true;
            else if (a->flags & TF_HAS_PARAM)
                any_param = true;
        }
        /* An error in an argument was already reported. A predicate whose
           argument is still an inference variable cannot be answered yet:
           queue it as a OB_REQ obligation, so the fixed point re-solves
           it once inference has bound the variable (solve_req.c). */
        if (bad_err)
            continue;
        if (has_unknown) {
            Infer *in = g->tcx ? g->tcx->infer : NULL;

            if (in) {
                const Req *rq = req_get(g, p->req);
                char why[256];

                /* Improve determining output positions now. A deferred
                   obligation runs at the inference fixed point, but the
                   call's result type is used by the next expression first
                   (`const it = iter.take(...); iter.count(it)`), so leaving
                   the output variable open makes the following call fail
                   with E311. */
                if (rq && req_nout(rq) > 0) {
                    const Type **improved = NULL;

                    if (req_improve(g, e, p->req,
                                    (const Type *const *)ap, nargs,
                                    &improved) && improved) {
                        for (j = 0; j < nargs; j++) {
                            if (!ap[j] || !has_var(ap[j]) || !improved[j] ||
                                has_var(improved[j]))
                                continue;
                            {
                                const Type *vt = ty_prune(ap[j]);

                                /* Leave an integer literal variable to the
                                   deferred obligation: an expected-type
                                   conflict must still report the `out`
                                   mismatch as E505 at the call site. */
                                if (vt && vt->kind == TY_VAR && vt->var &&
                                    vt->var->vk == VK_INT)
                                    continue;
                            }
                            if (!infer_unify(in, ap[j], improved[j],
                                             (InferOrigin){ call_at,
                                                            "requirement argument" }))
                                break;
                        }
                    }
                }
                snprintf(why, sizeof why, "required by the `where` clause of `%s`", name);
                solve_req_install(in, g, e);
                solve_req_defer(in, g, call_at, &sp, why);
            }
            continue;
        }
        if (!any_param) {
            Resolution res = req_resolve(g, e, sp.req, (const Type *const *)ap, nargs,
                                         RM_STRICT);

            if (res.kind == RES_FOUND || res.kind == RES_ASSUMED || res.kind == RES_BUILTIN)
                continue;
            errs += call_e505(g, name, def_at, call_at, &sp, &res);
        } else if (!env_holds(g, e, sp.req, (const Type *const *)ap, nargs)) {
            errs += call_e505(g, name, def_at, call_at, &sp, NULL);
        }
    }
    if (errs)
        return errs;

    /* Requirement 18: intern the instantiation with the erased type arguments
       and the const arguments. An argument still holding an error or a
       variable names no instantiation yet. */
    {
        const Type **targs = NULL;
        const ConstTerm **cargs = NULL;
        uint32_t nt = 0, nc = 0;
        bool known = true;
        Decl def = c->callee ? c->callee : gen->owner;
        Unit unit = NULL;

        if (gen->nparams) {
            targs = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *targs);
            cargs = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *cargs);
        }
        for (i = 0; i < gen->nparams && known; i++) {
            const GParam *p = &gen->params[i];
            const TyArg *v = subst_get(&c->sb, gen->owner, i);

            if (p->kind == GP_TYPE) {
                const Type *t = v && v->k == TA_TYPE && v->ty ? ty_zonk(g->tc, v->ty) : NULL;

                if (!t || has_err(t) || has_var(t)) {
                    known = false;
                    break;
                }
                targs[nt++] = t;
            } else if (p->kind == GP_CONST) {
                const ConstTerm *ct = v && v->k == TA_TERM ? v->term : NULL;

                if (ct)
                    ct = cterm_prune(g->tc, ct);
                if (!ct) {
                    known = false;
                    break;
                }
                cargs[nc++] = ct;
            }
        }
        if (known) {
            if (g->host.decl_unit)
                unit = g->host.decl_unit(g->host.ud, def);
            if (g->tcx && g->tcx->unit)
                unit = genh_unit_handle(g->tcx->unit);
            (void)inst_intern(g, def, (const Type *const *)targs, nt,
                              (const ConstTerm *const *)cargs, nc, call_at, unit);
        }
    }
    return errs;
}

/* ---- E305 at calls of inferred functions ---- */

static const char *plain_hint(const Type *t) {
    switch (t->kind) {
    case TY_OWN: return "own(_)";
    case TY_REF: return "ref(_)";
    case TY_MUT: return "^_";
    case TY_SLICE: return "[]_";
    case TY_SLICE_MUT: return "^[]_";
    case TY_STR: return "str";
    case TY_PTR: return "ptr(_)";
    case TY_GC: return "gc(_)";
    case TY_DYN: return "dyn_ref(_)";
    case TY_FN: return "(...) -> _";
    default: return "the intended type";
    }
}

static uint32_t inferred_one(GenCtx *g, const char *name, const char *what,
                             const Type *t, Pos at) {
    char ts[192];

    if (!t)
        return 0;
    t = ty_zonk(g->tc, t);
    t = ty_prune(t);
    if (!t || has_err(t) || has_var(t))
        return 0;
    if (ty_is_plain_value(t))
        return 0;
    ty_str_buf(g->tc, t, ts, sizeof ts);
    if (g->dg)
        (void)diag_add(g->dg, SEV_ERROR, E_305, at,
                       "call to `%s`: the %s is inferred as '%s', which is not a plain value; "
                       "write `%s` in the signature of `%s`",
                       name, what, ts, plain_hint(t), name);
    return 1;
}

uint32_t gcall_inferred_e305(GenCtx *g, Decl callee, const Type *inst_sig, Pos at) {
    const HirDef *hd;
    const Type *ft;
    const char *name;
    uint32_t errs = 0, j = 0, i;

    if (!g || !g->tc || !inst_sig)
        return 0;
    hd = genh_def(callee);
    if (!hd || !fn_kind(hd->kind))
        return 0;
    ft = ty_prune(inst_sig);
    if (!ft || ft->kind != TY_FN)
        return 0;
    name = callee_name(g, callee);
    for (i = 0; i < hd->as.fn.params.n; i++) {
        const HirDef *p = hd->as.fn.params.v[i];
        bool whole;

        if (!p || p->kind != DK_PARAM)
            continue;
        whole = !p->as.local.ty || p->as.local.ty->kind == HT_HOLE;
        if (whole && j < ft->n) {
            char what[128];
            const char *pn = p->name && g->tc ? tyctx_sym_str(g->tc, p->name) : "?";

            snprintf(what, sizeof what, "type of parameter `%s`", pn);
            errs += inferred_one(g, name, what, ft->kids[j], at);
        }
        j++;
    }
    if (!hd->as.fn.ret || hd->as.fn.ret->kind == HT_HOLE)
        errs += inferred_one(g, name, "result type", ft->elem, at);
    return errs;
}
