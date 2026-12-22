#include "sema/gen_hir.h"
#include "sema/collect.h"

#include <string.h>

#include "sema/resolve.h"
#include "sema/interface.h"
#include "syntax/ast.h"

/* the `Generics` of every item, and the shared collection helpers.

   For a declaration whose generics sema built (struct, union, enum, function,
   method, foreign function) the parameters are the resolver's `HirDef`s -- the very
   declarations the item's elaborated signature types mention, so the
   `CollectPK` table maps them back to `(item decl, index)` for
   `collect_rekey`. A source `type` alias has no built `HirGenerics`
   (hir_build_item.c never calls build_generics for NK_TYPE_ALIAS), so its
   parameters are synthesized from the AST here. Requirements and
   satisfactions get their `Generics` from collect_req.c / collect_sat.c, which
   use `collect_ast_generics` and record them with `gen_def`.

   `where` clauses of source items are also AST-only (sema builds no
   `HirConstraint` for a source unit; exports.c fills them when a.sci is
   read). Each `R(A1..An)` becomes a `Pred` whose `req` is the ReqId of `R`
   (`gen_collect_req` collects the requirement on demand, including one that
   lives in a prelude unit).

   A method's `Generics` is its type head's parameters (`nhead` of them, the resolver's
   `as.fn.gen.params`) followed by the method's own `T: type` / `const` /
   lifetime parameters (`as.fn.params` entries of kind TPARAM/CPARAM/LPARAM);
   the generics stage's one index space over `Generics.params` is what the PK entries use.

   Requirement 35: an `HT_TYPEOF` in a generic item's signature is resolved
   once here, with the item's `Env` installed (`tc_set_genv` + `gen_set_env`),
   through `ty_elab`, which routes `HT_TYPEOF` to the type checker's `tc_resolve_typeof`.
   The walk stops at a node typeck has already elaborated (`ht->ty` set by typeck):
   re-resolving a cached type would not be "once". */

Tc *collect_tc(GenCtx *g) {
    return g ? g->tcx : NULL;
}

Sema *collect_sema(GenCtx *g) {
    return g && g->tcx ? g->tcx->sema : NULL;
}

HirScope *collect_scope(Sema *s, HirScope *parent) {
    return s ? scope_new(s, parent, 2) : NULL;
}

void collect_pred_push(GenCtx *g, Pred **preds, uint32_t *npreds, const Pred *p) {
    uint32_t n = *npreds;
    Pred *nv = arena_alloc(g->ar, (size_t)(n + 1) * sizeof *nv);

    if (n)
        memcpy(nv, *preds, (size_t)n * sizeof *nv);
    nv[n] = *p;
    *preds = nv;
    *npreds = n + 1;
}

bool collect_is_lifetime_param(Sema *s, const Node *param) {
    const Node *ty;
    const char *w;

    if (!s || !param || param->kind != NK_PARAM || !param->a)
        return false;
    ty = param->a;
    if (ty->kind != NK_PATH || !ty->name || ty->list.n > 1)
        return false;
    w = intern_str(s->in, ty->name, NULL);
    return w && strcmp(w, "lifetime") == 0;
}

/* ---- rekeying the type checker's parameter keys to the generics stage's ---- */

static const ConstTerm *rekey_cterm(GenCtx *g, const ConstTerm *c, const CollectPK *pk, uint32_t npk) {
    uint32_t i;

    if (!c || c->k != CONST_PARAM)
        return c;                      /* values, and neutral normal forms (opaque) */
    for (i = 0; i < npk; i++)
        if (pk[i].def == (const HirDef *)c->decl)
            return cterm_param(g->tc, pk[i].owner, pk[i].idx);
    return c;
}

static const Type *const *rekey_kids(GenCtx *g, const Type *const *kids, uint32_t n,
                                     const CollectPK *pk, uint32_t npk) {
    const Type **v;
    uint32_t i;

    if (!kids || !n)
        return kids;
    v = arena_alloc(g->ar, (size_t)n * sizeof *v);
    for (i = 0; i < n; i++)
        v[i] = collect_rekey(g, kids[i], pk, npk);
    return v;
}

const Type *collect_rekey(GenCtx *g, const Type *t, const CollectPK *pk, uint32_t npk) {
    TyCtx *tc;
    uint32_t i;

    if (!g || !t || !pk || !npk)
        return t;
    tc = g->tc;
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_VAR:
        return t;
    case TY_STR:
        return ty_str(tc, t->rg);
    case TY_PTR:
        return ty_ptr(tc, collect_rekey(g, t->elem, pk, npk));
    case TY_CONST:
        return ty_const(tc, collect_rekey(g, t->elem, pk, npk));
    case TY_OWN:
        return ty_own(tc, collect_rekey(g, t->elem, pk, npk));
    case TY_GC:
        return ty_gc(tc, collect_rekey(g, t->elem, pk, npk));
    case TY_REF:
        return ty_ref(tc, t->rg, collect_rekey(g, t->elem, pk, npk));
    case TY_MUT:
        return ty_mut(tc, t->rg, collect_rekey(g, t->elem, pk, npk));
    case TY_SLICE:
    case TY_SLICE_MUT:
        return ty_slice(tc, t->rg, collect_rekey(g, t->elem, pk, npk), t->kind == TY_SLICE_MUT);
    case TY_ARRAY:
        return ty_array(tc, collect_rekey(g, t->elem, pk, npk), rekey_cterm(g, t->len, pk, npk));
    case TY_TUPLE:
        return ty_tuple(tc, rekey_kids(g, t->kids, t->n, pk, npk), t->n);
    case TY_FN:
        return ty_fn(tc, rekey_kids(g, t->kids, t->n, pk, npk), t->n,
                     collect_rekey(g, t->elem, pk, npk), t->aux);
    case TY_ADT: {
        const ConstTerm **cs = NULL;

        if (t->nct) {
            cs = arena_alloc(g->ar, (size_t)t->nct * sizeof *cs);
            for (i = 0; i < t->nct; i++)
                cs[i] = rekey_cterm(g, t->cargs[i], pk, npk);
        }
        return ty_adt(tc, t->decl, rekey_kids(g, t->kids, t->n, pk, npk), t->n,
                      t->rgs, t->nrg, cs, t->nct);
    }
    case TY_DYN:
        return ty_dyn(tc, (DynKind)(t->aux & 3), t->decl,
                      rekey_kids(g, t->kids, t->n, pk, npk), t->n, t->rg,
                      (uint8_t)(t->aux >> 2));
    case TY_PARAM:
        for (i = 0; i < npk; i++)
            if (pk[i].def == (const HirDef *)t->decl)
                return ty_param(tc, pk[i].owner, pk[i].idx);
        return t;
    case TY_VEC:
        return ty_vec(tc, collect_rekey(g, t->elem, pk, npk), rekey_cterm(g, t->len, pk, npk));
    case TY_MASK:
        return ty_mask(tc, rekey_cterm(g, t->len, pk, npk));
    default:
        return t;
    }
}

/* ---- one AST type node ---- */

const Type *collect_ast_type(GenCtx *g, Sema *s, HirScope *sc, const Node *node,
                             const CollectPK *pk, uint32_t npk, TypeofCx cx) {
    Tc *tc = collect_tc(g);
    HirTy *ht;

    if (!tc || !s || !sc || !node)
        return NULL;
    if (node->kind == NK_IDENT) {
        /* `T: R` is parsed as `R(T)` whose argument is a bare NK_IDENT, which
           hir_type does not take as a type; resolve it the same way. */
        ResolvedPath rp;
        HirTy *t;

        if (resolve_path(s, sc, UINT32_MAX, node, &rp) != 0 || !rp.def)
            return NULL;
        t = hty_new(s, HT_NAME, node_pos(node));
        t->def = rp.def;
        ht = t;
    } else {
        ht = hir_type(s, sc, node);
    }
    if (!ht)
        return NULL;
    return collect_rekey(g, ty_elab(tc, ht, cx), pk, npk);
}

/* ---- parameter lists ---- */

static GParam *grow_gp(GenCtx *g, GParam *v, uint32_t n, uint32_t add) {
    GParam *nv = arena_alloc(g->ar, (size_t)(n + add) * sizeof *nv);

    if (n)
        memcpy(nv, v, (size_t)n * sizeof *nv);
    return nv;
}

static CollectPK *grow_pk(GenCtx *g, CollectPK *v, uint32_t n, uint32_t add) {
    CollectPK *nv = arena_alloc(g->ar, (size_t)(n + add) * sizeof *nv);

    if (n)
        memcpy(nv, v, (size_t)n * sizeof *nv);
    return nv;
}

void collect_outlives(GenCtx *g, const Node *const *gn, uint32_t n, GParam *gps) {
    uint32_t i, j, k;

    if (!gn || !gps || !n)
        return;
    for (i = 0; i < n; i++) {
        const Node *gp = gn[i];
        uint32_t nb, cnt = 0;
        uint32_t *out;

        if (!gp || gp->aux != GP_LIFETIME || !gp->list.n)
            continue;
        nb = gp->list.n;
        out = arena_alloc(g->ar, (size_t)nb * sizeof *out);
        for (k = 0; k < nb; k++) {
            const Node *b = gp->list.v[k];

            if (!b || b->kind != NK_LIFETIME || !b->name)
                continue;
            for (j = 0; j < n; j++)
                if (j != i && gps[j].kind == GP_LIFETIME && gps[j].name == b->name) {
                    out[cnt++] = j;
                    break;
                }
        }
        if (cnt) {
            gps[i].outlives = out;
            gps[i].nout = cnt;
        }
    }
}

void collect_ast_generics(GenCtx *g, Sema *s, HirScope *sc, Decl owner,
                          const Node *gen, GParam **gps, uint32_t *ngps,
                          CollectPK **pk, uint32_t *npk) {
    uint32_t n, i, base = *ngps, pbase = *npk;
    const Node **gn;

    if (!g || !s || !sc || !gen || gen->kind != NK_GENERICS || !gen->list.n)
        return;
    n = gen->list.n;
    *gps = grow_gp(g, *gps, base, n);
    *pk = grow_pk(g, *pk, pbase, n);
    gn = arena_alloc(g->ar, (size_t)n * sizeof *gn);
    for (i = 0; i < n; i++) {
        const Node *gp = gen->list.v[i];
        GParamKind k = gp->aux == GP_CONST ? GP_CONST
                     : gp->aux == GP_LIFETIME ? GP_LIFETIME : GP_TYPE;
        DefKind dk = k == GP_CONST ? DK_CPARAM : k == GP_LIFETIME ? DK_LPARAM : DK_TPARAM;
        HirDef *pd = hdef_new(s, dk, gp->name, node_pos(gp), sc->unit);
        GParam *out = &(*gps)[base + i];

        memset(out, 0, sizeof *out);
        out->name = gp->name;
        out->kind = k;
        out->is_out = (gp->flags & NF_OUT) != 0;
        if (out->is_out)
            pd->flags |= DF_OUT;
        pd->ast = gp;
        if (k == GP_CONST && gp->a)
            pd->as.local.ty = hir_type(s, sc, gp->a);
        scope_declare(sc, pd);
        gn[i] = gp;
        (*pk)[pbase + i].def = pd;
        (*pk)[pbase + i].owner = owner;
        (*pk)[pbase + i].idx = base + i;
    }
    *ngps = base + n;
    *npk = pbase + n;
    /* A const parameter's own type is an integer/bool/char type and mentions
       no parameter, but elaborate it once the list is in scope all the same. */
    for (i = 0; i < n; i++) {
        const Node *gp = gen->list.v[i];

        if (gp->aux == GP_CONST && (*pk)[pbase + i].def->as.local.ty)
            (*gps)[base + i].cty = collect_rekey(g,
                ty_elab(collect_tc(g), (*pk)[pbase + i].def->as.local.ty, TYOF_LOCAL),
                *pk, *npk);
    }
    collect_outlives(g, gn, n, &(*gps)[base]);
}

/* ---- where clauses ---- */

void collect_ast_where(GenCtx *g, Sema *s, HirScope *sc, const Node *where,
                       const CollectPK *pk, uint32_t npk, Pred **preds, uint32_t *npreds) {
    uint32_t i;

    if (!g || !s || !sc || !where || where->kind != NK_WHERE)
        return;
    for (i = 0; i < where->list.n; i++) {
        const Node *c = where->list.v[i];
        ResolvedPath rp;
        ReqId id;
        Pred p;

        if (!c || c->kind != NK_CONSTRAINT || !c->a)
            continue;
        if (resolve_path(s, sc, UINT32_MAX, c->a, &rp) != 0 || !rp.def)
            continue;
        if (rp.def->kind != DK_REQ)
            continue;                  /* 's declaration rules report this */
        id = gen_collect_req(g, genh_decl(rp.def));
        if (!id)
            continue;
        memset(&p, 0, sizeof p);
        p.req = id;
        p.nargs = c->list.n;
        p.at = node_pos(c);
        if (p.nargs) {
            const Type **args = arena_alloc(g->ar, (size_t)p.nargs * sizeof *args);
            uint32_t k;

            for (k = 0; k < p.nargs; k++)
                args[k] = collect_ast_type(g, s, sc, c->list.v[k], pk, npk, TYOF_LOCAL);
            p.args = args;
        }
        collect_pred_push(g, preds, npreds, &p);
    }
}

void collect_hir_where(GenCtx *g, const HirGenerics *hg, const CollectPK *pk, uint32_t npk,
                       Pred **preds, uint32_t *npreds) {
    Tc *tc = collect_tc(g);
    uint32_t i;

    if (!g || !tc || !hg)
        return;
    for (i = 0; i < hg->nwhere; i++) {
        const struct HirConstraint *c = &hg->where[i];
        ReqId id;
        Pred p;
        uint32_t k;

        if (!c->req)
            continue;
        id = gen_collect_req(g, genh_decl(c->req));
        if (!id)
            continue;
        memset(&p, 0, sizeof p);
        p.req = id;
        p.nargs = c->args.n;
        p.at = c->pos;
        if (p.nargs) {
            const Type **args = arena_alloc(g->ar, (size_t)p.nargs * sizeof *args);

            for (k = 0; k < p.nargs; k++)
                args[k] = c->args.v[k]
                    ? collect_rekey(g, ty_elab(tc, c->args.v[k], TYOF_LOCAL), pk, npk)
                    : NULL;
            p.args = args;
        }
        collect_pred_push(g, preds, npreds, &p);
    }
}

/* ---- Requirement 35: typeof in a generic signature ---- */

static void resolve_typeof_tree(GenCtx *g, Tc *tc, HirTy *ht, TypeofCx cx) {
    uint32_t i;

    if (!ht)
        return;
    if (ht->kind == HT_TYPEOF) {
        if (!ht->ty)
            (void)ty_elab(tc, ht, cx);
        return;
    }
    if (!(ht->args.n == 1 && ht->args.v[0] == ht->inner))
        resolve_typeof_tree(g, tc, ht->inner, cx);
    resolve_typeof_tree(g, tc, ht->inner2, cx);
    for (i = 0; i < ht->args.n; i++)
        resolve_typeof_tree(g, tc, ht->args.v[i], cx);
}

static bool hty_has_typeof(const HirTy *ht) {
    uint32_t i;

    if (!ht)
        return false;
    if (ht->kind == HT_TYPEOF)
        return true;
    if (hty_has_typeof(ht->inner) || hty_has_typeof(ht->inner2))
        return true;
    for (i = 0; i < ht->args.n; i++)
        if (hty_has_typeof(ht->args.v[i]))
            return true;
    return false;
}

static void resolve_typeof_item(GenCtx *g, Tc *tc, const HirDef *d) {
    const Env *e;
    uint32_t i;
    const Generics *gen = gen_of(g, genh_decl(d));
    void *genv0;
    const Env *curenv0;
    HirDef *fn0;

    if (!gen || !gen->nparams)
        return;                        /* only a generic signature (Req 35) */
    e = env_new(g, gen);
    genv0 = tc_genv(tc);
    curenv0 = gen_env(g);
    fn0 = tc->fn;
    tc->fn = (HirDef *)d;
    tc_set_genv(tc, (void *)e);
    gen_set_env(g, e);
    switch (d->kind) {
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: {
        bool tf = hty_has_typeof(d->as.fn.ret);
        TypeofCx tcx = ((d->flags & (DF_PUB | DF_FOREIGN)) != 0 ||
                        d->kind == DK_FOREIGN_FN ||
                        (d->unit && d->unit->provided)) ? TYOF_PUB : TYOF_LOCAL;
        uint32_t np = d->as.fn.params.n;
        const Type **saved = arena_alloc(g->ar, (np ? np : 1) * sizeof *saved);

        for (i = 0; i < np; i++) {
            HirDef *p = d->as.fn.params.v[i];

            saved[i] = p ? p->ty : NULL;
            if (p && p->kind == DK_PARAM && hty_has_typeof(p->as.local.ty))
                tf = true;
        }
        for (i = 0; i < np; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (p && p->kind == DK_PARAM) {
                if (tf && p->as.local.ty && !p->ty) {
                    const Type *pt = ty_elab(tc, p->as.local.ty, tcx);

                    if (pt && pt->kind != TY_ERR && !(pt->flags & TF_HAS_ERR))
                        p->ty = pt;
                }
                resolve_typeof_tree(g, tc, p->as.local.ty, tcx);
            }
        }
        resolve_typeof_tree(g, tc, d->as.fn.ret, tcx);
        for (i = 0; i < np; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (p && p->kind == DK_PARAM)
                p->ty = saved[i];
        }
        break;
    }
    case DK_STRUCT: case DK_UNION:
        for (i = 0; i < d->as.agg.fields.n; i++)
            if (d->as.agg.fields.v[i])
                resolve_typeof_tree(g, tc, d->as.agg.fields.v[i]->as.field.ty, TYOF_LOCAL);
        break;
    case DK_ENUM:
        for (i = 0; i < d->as.en.variants.n; i++) {
            HirDef *v = d->as.en.variants.v[i];
            uint32_t k;

            for (k = 0; v && k < v->as.variant.payload.n; k++)
                resolve_typeof_tree(g, tc, v->as.variant.payload.v[k], TYOF_LOCAL);
        }
        break;
    case DK_ALIAS:
        resolve_typeof_tree(g, tc, d->as.alias.target, TYOF_LOCAL);
        break;
    default:
        break;
    }
    tc_set_genv(tc, genv0);
    gen_set_env(g, curenv0);
    tc->fn = fn0;
}

/* ---- the Generics of one item ---- */

static GParam gp_of_def(const HirDef *p) {
    GParam gp;

    memset(&gp, 0, sizeof gp);
    gp.name = p->name;
    gp.kind = p->kind == DK_CPARAM ? GP_CONST
            : p->kind == DK_LPARAM ? GP_LIFETIME : GP_TYPE;
    return gp;
}

static void fill_cty(GenCtx *g, Tc *tc, GParam *gp, const HirDef *p, const CollectPK *pk, uint32_t npk) {
    if (gp->kind != GP_CONST || !p->as.local.ty)
        return;
    gp->cty = collect_rekey(g, ty_elab(tc, p->as.local.ty, TYOF_LOCAL), pk, npk);
}

/* The AST `NK_GPARAM` nodes of a source item's generics, in the same order as
   `defs`: for an aggregate/enum that is the node's own `NK_GENERICS` list; for
   a function, its type head's list (the `nhead` head parameters) followed by
   the `NK_GPARAM`s written in the parameter list. */
typedef struct AstGens {
    const Node **v; uint32_t n;
} AstGens;

static void ast_gens_push(GenCtx *g, AstGens *a, const Node *n) {
    const Node **v = arena_alloc(g->ar, (size_t)(a->n + 1) * sizeof *v);

    if (a->n)
        memcpy(v, a->v, (size_t)a->n * sizeof *v);
    v[a->n++] = n;
    a->v = v;
}

static void ast_gens_of(GenCtx *g, const HirDef *d, AstGens *out) {
    const Node *ast = d->ast;

    memset(out, 0, sizeof *out);
    if (!ast)
        return;
    if (ast->kind == NK_STRUCT || ast->kind == NK_UNION || ast->kind == NK_ENUM ||
        ast->kind == NK_TYPE_ALIAS) {
        const Node *gen = ast->a;
        uint32_t i;

        if (!gen || gen->kind != NK_GENERICS)
            return;
        for (i = 0; i < gen->list.n; i++)
            if (gen->list.v[i] && gen->list.v[i]->kind == NK_GPARAM)
                ast_gens_push(g, out, gen->list.v[i]);
        return;
    }
    if (ast->kind != NK_FN)
        return;
    {
        const Node *head = ast->a && ast->a->kind == NK_TYPE_HEAD ? ast->a->a : NULL;
        uint32_t i;

        if (head && head->kind == NK_GENERICS)
            for (i = 0; i < head->list.n; i++)
                if (head->list.v[i] && head->list.v[i]->kind == NK_GPARAM)
                    ast_gens_push(g, out, head->list.v[i]);
        for (i = 0; i < ast->list.n; i++)
            if (ast->list.v[i] && ast->list.v[i]->kind == NK_GPARAM)
                ast_gens_push(g, out, ast->list.v[i]);
    }
}

static void gen_collect_item(GenCtx *g, Sema *s, Tc *tc, HirUnit *hu, HirDef *d) {
    Decl owner = genh_decl(d);
    HirScope *sc = collect_scope(s, hu->scope);
    GParam *gps = NULL;
    uint32_t ngp = 0, nhead = 0;
    CollectPK *pk = NULL;
    uint32_t npk = 0;
    Pred *preds = NULL;
    uint32_t npreds = 0;
    Generics *gen;
    AstGens ag;
    bool source = genh_has_ast(d);

    ast_gens_of(g, d, &ag);
    switch (d->kind) {
    case DK_STRUCT: case DK_UNION: case DK_ENUM: {
        const HirDefs *hp = genh_gparams(d);
        uint32_t i, n = hp ? hp->n : 0;

        if (n) {
            gps = grow_gp(g, NULL, 0, n);
            pk = grow_pk(g, NULL, 0, n);
        }
        for (i = 0; i < n; i++) {
            const HirDef *p = hp->v[i];

            gps[i] = gp_of_def(p);
            scope_declare(sc, (HirDef *)p);
            pk[i].def = p;
            pk[i].owner = owner;
            pk[i].idx = i;
        }
        for (i = 0; i < n; i++)
            fill_cty(g, tc, &gps[i], hp->v[i], pk, n);
        ngp = n;
        npk = n;
        collect_outlives(g, ag.n == n ? ag.v : NULL, n, gps);
        if (source) {
            const Node *where = d->ast->b;

            collect_ast_where(g, s, sc, where, pk, npk, &preds, &npreds);
        } else {
            collect_hir_where(g, genh_gen(d), pk, npk, &preds, &npreds);
        }
        break;
    }
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: {
        const HirGenerics *hg = genh_gen(d);
        uint32_t i, nh = hg ? hg->params.n : 0, no = 0;
        const HirDef **defs;

        for (i = 0; i < d->as.fn.params.n; i++) {
            DefKind k = d->as.fn.params.v[i] ? d->as.fn.params.v[i]->kind : DK_NONE;

            if (k == DK_TPARAM || k == DK_CPARAM || k == DK_LPARAM)
                no++;
        }
        defs = arena_alloc(g->ar, (size_t)(nh + no + 1) * sizeof *defs);
        gps = grow_gp(g, NULL, 0, nh + no);
        pk = grow_pk(g, NULL, 0, nh + no);
        for (i = 0; i < nh; i++) {
            const HirDef *p = hg->params.v[i];

            defs[i] = p;
            gps[i] = gp_of_def(p);
            scope_declare(sc, (HirDef *)p);
            pk[i].def = p;
            pk[i].owner = owner;
            pk[i].idx = i;
        }
        {
            uint32_t k = nh;

            for (i = 0; i < d->as.fn.params.n; i++) {
                const HirDef *p = d->as.fn.params.v[i];
                DefKind dk = p ? p->kind : DK_NONE;

                if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
                    continue;
                defs[k] = p;
                gps[k] = gp_of_def(p);
                scope_declare(sc, (HirDef *)p);
                pk[k].def = p;
                pk[k].owner = owner;
                pk[k].idx = k;
                k++;
            }
        }
        ngp = nh + no;
        npk = ngp;
        nhead = nh;
        for (i = 0; i < ngp; i++)
            fill_cty(g, tc, &gps[i], defs[i], pk, npk);
        collect_outlives(g, ag.n == ngp ? ag.v : NULL, ngp, gps);
        if (source) {
            const Node *where = d->ast->d;

            collect_ast_where(g, s, sc, where, pk, npk, &preds, &npreds);
        } else {
            collect_hir_where(g, hg, pk, npk, &preds, &npreds);
        }
        break;
    }
    case DK_ALIAS: {
        if (source) {
            collect_ast_generics(g, s, sc, owner, d->ast->a, &gps, &ngp, &pk, &npk);
        } else {
            const HirDefs *hp = genh_gparams(d);
            uint32_t i, n = hp ? hp->n : 0;

            if (n) {
                gps = grow_gp(g, NULL, 0, n);
                pk = grow_pk(g, NULL, 0, n);
            }
            for (i = 0; i < n; i++) {
                const HirDef *p = hp->v[i];

                gps[i] = gp_of_def(p);
                scope_declare(sc, (HirDef *)p);
                pk[i].def = p;
                pk[i].owner = owner;
                pk[i].idx = i;
            }
            ngp = n;
            npk = n;
            for (i = 0; i < ngp; i++)
                fill_cty(g, tc, &gps[i], hp->v[i], pk, npk);
            collect_hir_where(g, genh_gen(d), pk, npk, &preds, &npreds);
        }
        break;
    }
    default:
        return;
    }
    gen = arena_alloc(g->ar, sizeof *gen);
    memset(gen, 0, sizeof *gen);
    gen->owner = owner;
    gen->params = gps;
    gen->nparams = ngp;
    gen->nhead = nhead;
    gen->where = preds;
    gen->nwhere = npreds;
    gen_def(g, owner, gen);
}

/* A declaration of an imported unit lives in the module's Exports, not in
   its `items`: the source parsed for an interface-loaded module is never
   processed. Collect its `Generics` (hence its `where`) so gen_of answers
   for an imported generic struct or function too (SW-1 cases d and e). */
static void gen_collect_exported(GenCtx *g, Sema *s, Tc *tc, HirUnit *hu, HirDef *d) {
    if (!d || gen_of(g, genh_decl(d)))
        return;
    switch (d->kind) {
    case DK_STRUCT: case DK_UNION: case DK_ENUM:
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN:
    case DK_ALIAS:
        tc->fn = d;
        gen_collect_item(g, s, tc, hu, d);
        break;
    default:
        break;
    }
}

void gen_collect_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    Sema *s = collect_sema(g);
    Tc *tc = collect_tc(g);
    HirUnit *tcu0;
    HirDef *f0;
    uint32_t i;

    if (!g || !hu || !s || !tc)
        return;
    tcu0 = tc->unit;
    f0 = tc->fn;
    tc->unit = (HirUnit *)hu;
    for (i = 0; i < hu->items.n; i++) {
        HirDef *d = hu->items.v[i];

        if (!d)
            continue;
        switch (d->kind) {
        case DK_STRUCT: case DK_UNION: case DK_ENUM:
        case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN:
        case DK_ALIAS:
            tc->fn = d;
            gen_collect_item(g, s, tc, (HirUnit *)hu, d);
            break;
        default:
            break;
        }
    }
    /* The hidden list holds private generated items too; the item loop above
       covers the declarations `gen_of` is asked about (Type.decl of a field
       or a call is one of `items`). The module's exported stubs come after:
       an imported declaration is not in this unit's `items`. */
    if (hu->mod && hu->mod->exp) {
        const Exports *exp = hu->mod->exp;

        for (i = 0; i < exp->pub->n; i++)
            gen_collect_exported(g, s, tc, (HirUnit *)hu, exp->pub->v[i]);
        for (i = 0; i < exp->hidden.n; i++)
            gen_collect_exported(g, s, tc, (HirUnit *)hu, exp->hidden.v[i]);
        for (i = 0; i < exp->ctclosure.n; i++)
            gen_collect_exported(g, s, tc, (HirUnit *)hu, exp->ctclosure.v[i]);
    }
    tc->unit = tcu0;
    tc->fn = f0;
}

void gen_resolve_typeof_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    Sema *s = collect_sema(g);
    Tc *tc = collect_tc(g);
    HirUnit *tcu0;
    HirDef *f0;
    uint32_t i;

    if (!g || !hu || !s || !tc)
        return;
    tcu0 = tc->unit;
    f0 = tc->fn;
    tc->unit = (HirUnit *)hu;
    for (i = 0; i < hu->items.n; i++) {
        HirDef *d = hu->items.v[i];

        if (!d)
            continue;
        switch (d->kind) {
        case DK_STRUCT: case DK_UNION: case DK_ENUM:
        case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN:
        case DK_ALIAS:
            tc->fn = d;
            resolve_typeof_item(g, tc, d);
            break;
        default:
            break;
        }
    }
    tc->unit = tcu0;
    tc->fn = f0;
}
