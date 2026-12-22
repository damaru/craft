#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/gen_hir.h"

/* transparent type aliases (generics.md §3, Requirement 19).

   `type Name(P...) = T;` denotes `T` with the parameters substituted; the
   result is checked for well-formedness in the use's environment (Q156).
   The arguments are matched against the alias's parameter list by position
   and kind (E300 for a wrong count, E308 for an argument of the wrong kind);
   lifetime arguments may be omitted (elision gives an elided region). The
   substitution is the type checker's kind-indexed `ty_subst`, because an alias target is
   elaborated by the type checker's ty_elab and its parameters are the typeck parameter
   declarations (alias targets contain no other owner's parameters). */

typedef struct AParam {
    Sym name;
    GParamKind kind;
} AParam;

static AParam *alias_params(GenCtx *g, const HirDef *hd, uint32_t *out_n) {
    AParam *ps = NULL;
    uint32_t n = 0, i;

    *out_n = 0;
    {
        const Generics *gen = gen_of(g, genh_decl(hd));

        if (gen && gen->nparams) {
            ps = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *ps);
            for (i = 0; i < gen->nparams; i++) {
                ps[i].name = gen->params[i].name;
                ps[i].kind = gen->params[i].kind;
            }
            *out_n = gen->nparams;
            return ps;
        }
    }
    {
        const HirGenerics *hg = genh_gen(hd);

        if (hg && hg->params.n) {
            ps = arena_alloc(g->ar, (size_t)hg->params.n * sizeof *ps);
            for (i = 0; i < hg->params.n; i++) {
                const HirDef *p = hg->params.v[i];

                if (!p)
                    continue;
                ps[n].name = p->name;
                ps[n].kind = p->kind == DK_LPARAM ? GP_LIFETIME
                           : p->kind == DK_CPARAM ? GP_CONST : GP_TYPE;
                n++;
            }
            *out_n = n;
            return ps;
        }
    }
    if (hd->ast && hd->ast->kind == NK_TYPE_ALIAS && hd->ast->a &&
        hd->ast->a->kind == NK_GENERICS) {
        const Node *gen = hd->ast->a;

        ps = arena_alloc(g->ar, (size_t)(gen->list.n ? gen->list.n : 1) * sizeof *ps);
        for (i = 0; i < gen->list.n; i++) {
            const Node *gp = gen->list.v[i];

            if (!gp || gp->kind != NK_GPARAM)
                continue;
            ps[n].name = gp->name;
            ps[n].kind = gp->aux == GP_LIFETIME ? GP_LIFETIME
                       : gp->aux == GP_CONST ? GP_CONST : GP_TYPE;
            n++;
        }
        *out_n = n;
    }
    return ps;
}

const Type *alias_expand(GenCtx *g, const Env *e, Decl alias, const TyArg *args,
                         uint32_t n, Pos at) {
    const HirDef *hd;
    AParam *ps;
    uint32_t nparams = 0, i, ai = 0;
    const Type **targs = NULL;
    const Region **rargs = NULL;
    const ConstTerm **cargs = NULL;
    uint32_t nt = 0, nr = 0, nc = 0;
    const HirTy *target;
    const Type *tgt, *res;
    TySubst sub;
    bool bad = false, bad_kind = false;
    uint32_t missing = 0;
    const char *aname;

    if (!g || !g->tc)
        return NULL;
    hd = genh_def(alias);
    aname = hd && hd->name && g->tc ? tyctx_sym_str(g->tc, hd->name) : "?";
    if (!hd || hd->kind != DK_ALIAS) {
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_300, at, "`%s` is not a type alias", aname);
        return ty_err(g->tc);
    }
    ps = alias_params(g, hd, &nparams);
    if (nparams) {
        targs = arena_alloc(g->ar, (size_t)nparams * sizeof *targs);
        rargs = arena_alloc(g->ar, (size_t)nparams * sizeof *rargs);
        cargs = arena_alloc(g->ar, (size_t)nparams * sizeof *cargs);
    }
    for (i = 0; i < nparams; i++) {
        const TyArg *a = ai < n ? &args[ai] : NULL;

        switch (ps[i].kind) {
        case GP_LIFETIME:
            if (a && a->k == TA_REGION) {
                rargs[nr++] = a->rg ? a->rg : region_elided(g->tc);
                ai++;
            } else {
                rargs[nr++] = region_elided(g->tc);
            }
            break;
        case GP_TYPE:
            if (!a) {
                bad = true;
                missing++;
                targs[nt++] = ty_err(g->tc);
            } else if (a->k != TA_TYPE || !a->ty) {
                if (g->dg)
                    (void)diag_add(g->dg, SEV_ERROR, E_308, at,
                        "argument %u of type alias `%s` must be a type", ai + 1u, aname);
                bad = true;
                bad_kind = true;
                targs[nt++] = ty_err(g->tc);
                ai++;
            } else {
                targs[nt++] = a->ty;
                ai++;
            }
            break;
        case GP_CONST:
            if (!a) {
                bad = true;
                missing++;
                cargs[nc++] = cterm_val(g->tc, 0);
            } else if (a->k != TA_TERM || !a->term) {
                if (g->dg)
                    (void)diag_add(g->dg, SEV_ERROR, E_308, at,
                        "argument %u of type alias `%s` must be a constant", ai + 1u, aname);
                bad = true;
                bad_kind = true;
                cargs[nc++] = cterm_val(g->tc, 0);
                ai++;
            } else {
                cargs[nc++] = a->term;
                ai++;
            }
            break;
        default:
            if (a)
                ai++;
            break;
        }
    }
    if (ai < n) {
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_300, at,
                "type alias `%s` expects %u argument%s, got %u",
                aname, (unsigned)nparams, nparams == 1 ? "" : "s", (unsigned)n);
        bad = true;
    } else if (missing && !bad_kind) {
        uint32_t need = 0;

        for (i = 0; i < nparams; i++)
            if (ps[i].kind != GP_LIFETIME)
                need++;
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_300, at,
                "type alias `%s` expects %u argument%s, got %u",
                aname, (unsigned)need, need == 1 ? "" : "s", (unsigned)n);
    }
    if (bad)
        return ty_err(g->tc);
    target = hd->as.alias.target;
    tgt = target ? target->ty : NULL;
    if (!tgt && target && g->tcx) {
        Tc *tc = g->tcx;
        HirUnit *u0 = tc->unit;

        tc->unit = hd->unit;
        tgt = ty_elab(tc, (HirTy *)(void *)target, TYOF_LOCAL);
        tc->unit = u0;
    }
    if (!tgt) {
        if (g->dg)
            (void)diag_add(g->dg, SEV_ERROR, E_300, at,
                "type alias `%s` has no target type", aname);
        return ty_err(g->tc);
    }
    memset(&sub, 0, sizeof sub);
    sub.types = targs;
    sub.ntypes = nt;
    sub.rgs = rargs;
    sub.nrgs = nr;
    sub.consts = cargs;
    sub.nconsts = nc;
    res = ty_subst(g->tc, tgt, &sub);
    if (res)
        (void)wf_check(g, e, res, at, WF_ALIAS);
    return res ? res : ty_err(g->tc);
}
