#include "sema/gen_hir.h"
#include "sema/collect.h"

#include <string.h>

#include "sema/resolve.h"
#include "syntax/ast.h"

/* `Req` from requirement items.

   A requirement item of the unit being compiled has only its AST
   (`NK_REQUIREMENT`: `a` = `NK_GENERICS`, `b` = `NK_WHERE`, `list` = the
   `NK_FN` operations and `NK_LAW` laws); sema never builds `as.req.gen/ops/laws`
   for source (gen_hir.h records the asymmetry). So the record is read from
   the AST:

     - parameters: `collect_ast_generics` synthesizes the parameter `HirDef`s
       in a fresh scope (so `T` in `where Ord(T)` and in an operation signature
       resolves), and the `CollectPK` maps them to `(requirement decl, index)`;
     - prerequisites: the requirement's `where`, each `R(args)` a `Pred` whose
       `req` is collected on demand through `gen_collect_req` (a prelude
       requirement is collected from its own unit's AST the first time any
       item names it);
     - operations: one `ReqOp` per `NK_FN`. Its own parameters are the
       `NK_GPARAM`s and the `a: lifetime` parameters of its parameter list
       (parser parses the latter as an `NK_PARAM` whose type node is the path
       `lifetime`); they get their own `Generics` owned by a synthesized
       `DK_REQ_OP` declaration (the requirement's AST has no `HirDef` for an
       operation). The signature is a `TY_FN` over the value parameters and
       the result; an elided lifetime in it stays `RG_ELIDED` (the type checker's
       `ty_ctor`), which is what the borrow checker's elision expects. `self` mode is the
       receiver of the parameter named `self`. A `requires`/`ensures` clause
       is kept opaque (`ReqOp.contracts` is the operation's `NK_FN` node, whose
       `list2` holds the `NK_CONTRACT` nodes) and `has_requires` records
       whether a `requires` clause is present ('s contract-line rule);
     - laws: one `ReqLaw` per `NK_LAW` member, kept opaque (`hir` is the node,
       `nparams` the number of its declared parameters, `def` a synthesized
       `DK_LAW` declaration so a satisfaction's law line can name it);
     - `req_bind_known` binds the record to a prelude name when `GenHost.wk`
       returns its declaration (`RQ_*` flags and `req_known`).

   Requirement 35: an operation signature's `HT_TYPEOF` is resolved here,
   once, with the requirement's `Env` installed by `tc_set_genv` (and
   `gen_set_env` for the type checker's ParamOracle), through the type checker's `ty_elab`, which routes
   `HT_TYPEOF` to `tc_resolve_typeof`. An operand over the requirement's
   abstract parameters needs the generics stage's `param_use` hook, so until those
   land such an operand answers with the type checker's default E399 -- the resolution still
   happens at the one place Requirement 35 names.

   An imported requirement (no AST, read from a `.crafti`) carries its parameters,
   prerequisites and member names in `as.req`; its operations have no
   signatures there (the resolver's `requirement_rec` writes only their names), so an
   imported operation keeps `sig == NULL`. */

static void tc_push(Tc *tc, HirUnit *hu, HirDef *fn, HirUnit **u0, HirDef **f0) {
    *u0 = tc->unit;
    *f0 = tc->fn;
    tc->unit = hu;
    tc->fn = fn;
}

static void tc_pop(Tc *tc, HirUnit *u0, HirDef *f0) {
    tc->unit = u0;
    tc->fn = f0;
}

/* ---- imported requirement (a.sci record, no AST) ---- */

static Pred *imported_prereqs(GenCtx *g, const HirDef *d, const CollectPK *pk, uint32_t npk,
                              uint32_t *nout) {
    const HirTys *pre = genh_req_prereqs(d);
    Pred *preds = NULL;
    uint32_t n = 0, i;
    Tc *tc = collect_tc(g);

    *nout = 0;
    if (!tc || !pre || !pre->n)
        return NULL;
    for (i = 0; i < pre->n; i++) {
        HirTy *ht = pre->v[i];
        Pred p;

        /* Each prereq is a requirement application `R(A1..An)` (an HT_NAME
           whose def is the requirement declaration). */
        if (!ht || ht->kind != HT_NAME || !ht->def || ht->def->kind != DK_REQ)
            continue;
        memset(&p, 0, sizeof p);
        p.req = gen_collect_req(g, genh_decl(ht->def));
        if (!p.req)
            continue;
        p.nargs = ht->args.n;
        p.at = ht->pos;
        if (p.nargs) {
            const Type **args = arena_alloc(g->ar, (size_t)p.nargs * sizeof *args);
            uint32_t k;

            for (k = 0; k < p.nargs; k++)
                args[k] = ht->args.v[k]
                    ? collect_rekey(g, ty_elab(tc, ht->args.v[k], TYOF_LOCAL), pk, npk)
                    : NULL;
            p.args = args;
        }
        collect_pred_push(g, &preds, &n, &p);
    }
    *nout = n;
    return preds;
}

static ReqId collect_imported(GenCtx *g, const HirDef *d, HirUnit *hu) {
    Sema *s = collect_sema(g);
    Tc *tc = collect_tc(g);
    CollectPK *pk = NULL;
    GParam *gps = NULL;
    uint32_t i, ngp = 0, npk = 0, npreds = 0;
    Req r;
    Req *rr;
    ReqId id;
    Pred *preds;
    const HirDefs *ops = genh_req_ops(d), *laws = genh_req_laws(d);
    HirUnit *u0;
    HirDef *f0;

    tc_push(tc, hu, NULL, &u0, &f0);
    {
        const HirDefs *hp = genh_gparams(d);
        uint32_t n = hp ? hp->n : 0;

        if (n) {
            gps = arena_alloc(g->ar, (size_t)n * sizeof *gps);
            pk = arena_alloc(g->ar, (size_t)n * sizeof *pk);
            memset(gps, 0, (size_t)n * sizeof *gps);
        }
        for (i = 0; i < n; i++) {
            const HirDef *p = hp->v[i];

            gps[i].name = p->name;
            gps[i].kind = p->kind == DK_CPARAM ? GP_CONST
                        : p->kind == DK_LPARAM ? GP_LIFETIME : GP_TYPE;
            gps[i].is_out = (p->flags & DF_OUT) != 0;
            pk[i].def = p;
            pk[i].owner = genh_decl(d);
            pk[i].idx = i;
        }
        ngp = n;
        npk = n;
        for (i = 0; i < n; i++) {
            const HirDef *p = hp->v[i];

            if (gps[i].kind == GP_CONST && p->as.local.ty)
                gps[i].cty = collect_rekey(g, ty_elab(tc, p->as.local.ty, TYOF_LOCAL), pk, npk);
        }
    }
    memset(&r, 0, sizeof r);
    r.def = genh_decl(d);
    r.name = d->name;
    r.unit = (Unit)hu;
    r.at = d->pos;
    r.gen.owner = r.def;
    r.gen.params = gps;
    r.gen.nparams = ngp;
    id = req_add(g, &r);
    rr = (Req *)req_get(g, id);
    preds = imported_prereqs(g, d, pk, npk, &npreds);
    rr->gen.where = preds;
    rr->gen.nwhere = npreds;
    /* the where of the.sci record too, when the prereq list was empty */
    if (!npreds)
        collect_hir_where(g, genh_gen(d), pk, npk, &rr->gen.where, &rr->gen.nwhere);
    if (ops && ops->n) {
        ReqOp *ov = arena_alloc(g->ar, (size_t)ops->n * sizeof *ov);

        memset(ov, 0, (size_t)ops->n * sizeof *ov);
        for (i = 0; i < ops->n; i++) {
            const HirDef *od = ops->v[i];
            uint32_t k, nval = 0;
            const Type **ptys = NULL;
            const Type *ret;

            if (!od)
                continue;
            ov[i].name = od->name;
            ov[i].def = genh_decl(od);
            ov[i].gen.owner = genh_decl(od);
            ov[i].at = od->pos;
            /* An operation signature carried by the interface: elaborate its
               parameter and result types in the requirement's scope
               (item 5). A result the interface leaves unwritten
               (`ret _`) is the operation's `void`; an operation with no
               written result type is a valid declaration. */
            for (k = 0; k < od->as.fn.params.n; k++) {
                const HirDef *p = od->as.fn.params.v[k];

                if (p && p->kind == DK_PARAM)
                    nval++;
            }
            ptys = nval ? arena_alloc(g->ar, (size_t)nval * sizeof *ptys) : NULL;
            {
                uint32_t j = 0;
                HirDef *f0save = tc->fn;
                Subst sb;
                TyArg *av;
                uint32_t nbind = 0, bi;

                /* ty_elab keys an HT_NAME parameter by its declaration def;
                   the requirement's substitution in `ty_apply` keys it by
                   the requirement declaration and its parameter index. Bind
                   each requirement parameter def to the owner-keyed form. */
                subst_init(&sb, g->ar);
                av = d->as.req.gen.params.n
                         ? arena_alloc(g->ar, d->as.req.gen.params.n * sizeof *av)
                         : NULL;
                for (bi = 0; bi < d->as.req.gen.params.n; bi++) {
                    const HirDef *gd = d->as.req.gen.params.v[bi];
                    uint32_t ti = 0, x;

                    if (!gd || gd->kind != DK_TPARAM)
                        continue;
                    for (x = 0; x < bi; x++)
                        if (d->as.req.gen.params.v[x] &&
                            d->as.req.gen.params.v[x]->kind == DK_TPARAM)
                            ti++;
                    memset(&av[nbind], 0, sizeof av[nbind]);
                    av[nbind].k = TA_TYPE;
                    av[nbind].ty = ty_param(tc->tctx, (const HirDef *)d, ti);
                    subst_bind(&sb, gd, ti, av[nbind]);
                    nbind++;
                }
                tc->fn = (HirDef *)od;
                for (k = 0; k < od->as.fn.params.n; k++) {
                    const HirDef *p = od->as.fn.params.v[k];
                    const Type *t;

                    if (!p || p->kind != DK_PARAM)
                        continue;
                    t = p->as.local.ty ? ty_elab(tc, p->as.local.ty, TYOF_LOCAL)
                                       : ty_err(g->tc);
                    if (t && nbind)
                        t = ty_apply(tc->tctx, t, &sb);
                    if (j < nval)
                        ptys[j++] = t;
                }
                ret = od->as.fn.ret ? ty_elab(tc, od->as.fn.ret, TYOF_LOCAL)
                                    : ty_prim(g->tc, P_VOID);
                if (ret && nbind)
                    ret = ty_apply(tc->tctx, ret, &sb);
                tc->fn = f0save;
            }
            ov[i].sig = ty_fn(g->tc, ptys, nval, ret ? ret : ty_err(g->tc), 0);
            /* generics D05: the operation's own type/const parameters and its own
               `where` (Q175). The interface carries both since req_op_rec
               writes them; an operation without them keeps an empty record. */
            {
                const HirGenerics *og = &od->as.fn.gen;
                uint32_t nh = 0, nown = 0, j;
                CollectPK *opk = NULL;

                /* The operation's own parameters: hir_fn keeps a
                   parameter-list generic (`fn hash(H: type,...)`) among
                   as.fn.params, and the interface reader rebuilds them the
                   same way. */
                for (j = 0; j < od->as.fn.params.n; j++) {
                    const HirDef *p = od->as.fn.params.v[j];

                    if (p && (p->kind == DK_TPARAM || p->kind == DK_CPARAM ||
                              p->kind == DK_LPARAM))
                        nh++;
                }
                if (nh) {
                    GParam *ogp = arena_alloc(g->ar, (size_t)nh * sizeof *ogp);
                    uint32_t oi = 0, ti = 0;

                    memset(ogp, 0, (size_t)nh * sizeof *ogp);
                    for (j = 0; j < od->as.fn.params.n; j++) {
                        const HirDef *p = od->as.fn.params.v[j];

                        if (!p || (p->kind != DK_TPARAM && p->kind != DK_CPARAM &&
                                   p->kind != DK_LPARAM))
                            continue;
                        ogp[oi].name = p->name;
                        ogp[oi].kind = p->kind == DK_CPARAM ? GP_CONST
                                     : p->kind == DK_LPARAM ? GP_LIFETIME : GP_TYPE;
                        if (p->kind == DK_TPARAM)
                            ti++;
                        oi++;
                    }
                    ov[i].gen.params = ogp;
                    ov[i].gen.nparams = nh;
                    (void)ti;
                }
                nown = npk + nh;
                if (nown) {
                    uint32_t oi = 0;

                    opk = arena_alloc(g->ar, (size_t)nown * sizeof *opk);
                    if (npk)
                        memcpy(opk, pk, (size_t)npk * sizeof *opk);
                    for (j = 0; j < od->as.fn.params.n; j++) {
                        const HirDef *p = od->as.fn.params.v[j];

                        if (!p || (p->kind != DK_TPARAM && p->kind != DK_CPARAM &&
                                   p->kind != DK_LPARAM))
                            continue;
                        opk[npk + oi].def = p;
                        opk[npk + oi].owner = genh_decl(od);
                        opk[npk + oi].idx = oi;
                        oi++;
                    }
                }
                /* The signature types were elaborated before the operation's
                   own parameters had their CollectPK table; rekey them from
                   the type checker's parameter-declaration key to the generics stage's (owner, index) so
                   `ty_apply` substitutes the operation's own type parameters
                   (`Hash.hash(H,...)`). */
                if (opk && nown) {
                    uint32_t pk_i;

                    for (pk_i = 0; pk_i < nval; pk_i++)
                        if (ptys[pk_i])
                            ptys[pk_i] = collect_rekey(g, ptys[pk_i], opk, nown);
                    if (ret)
                        ret = collect_rekey(g, ret, opk, nown);
                    ov[i].sig = ty_fn(g->tc, ptys, nval,
                                      ret ? ret : ty_err(g->tc), 0);
                }
                if (og && og->nwhere) {
                    Tc *otc = collect_tc(g);
                    HirDef *f0 = otc ? otc->fn : NULL;

                    /* The operation's own parameters resolve in its scope. */
                    if (otc)
                        otc->fn = (HirDef *)od;
                    collect_hir_where(g, og, opk, nown, &ov[i].gen.where,
                                      &ov[i].gen.nwhere);
                    if (otc)
                        otc->fn = f0;
                }
            }
        }
        rr->ops = ov;
        rr->nops = ops->n;
    }
    if (laws && laws->n) {
        ReqLaw *lv = arena_alloc(g->ar, (size_t)laws->n * sizeof *lv);

        memset(lv, 0, (size_t)laws->n * sizeof *lv);
        for (i = 0; i < laws->n; i++) {
            const HirDef *ld = laws->v[i];

            if (!ld)
                continue;
            lv[i].name = ld->name;
            lv[i].def = genh_decl(ld);
            lv[i].at = ld->pos;
        }
        rr->laws = lv;
        rr->nlaws = laws->n;
    }
    tc_pop(tc, u0, f0);
    gen_def(g, r.def, &rr->gen);
    (void)req_bind_known(g, id);
    (void)s;
    return id;
}

/* ---- one source operation ---- */

static SelfMode self_mode_of(Sema *s, const Node *fn) {
    uint32_t i;

    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];
        const Node *ty;
        const char *w;

        if (!p || p->kind != NK_PARAM || !p->name)
            continue;
        w = intern_str(s->in, p->name, NULL);
        if (!w || strcmp(w, "self") != 0)
            continue;
        ty = p->a;
        if (!ty)
            return SELF_VAL;
        if (ty->kind == NK_TY_PREFIX && ty->aux == TYPFX_WORD && ty->name) {
            const char *pw = intern_str(s->in, ty->name, NULL);

            if (pw && strcmp(pw, "ref") == 0)
                return SELF_REF;
            if (pw && strcmp(pw, "mut") == 0)
                return SELF_MUT;
            if (pw && strcmp(pw, "own") == 0)
                return SELF_OWN;
        }
        return SELF_VAL;               /* `self: T`, taken by value */
    }
    return SELF_NONE;
}

static bool has_contract(const Node *fn, ContractKind kind) {
    uint32_t i;

    for (i = 0; i < fn->list2.n; i++) {
        const Node *c = fn->list2.v[i];

        if (c && c->kind == NK_CONTRACT && c->aux == (uint16_t)kind)
            return true;
    }
    return false;
}

static void op_add_param(GenCtx *g, Sema *s, HirScope *sc, HirUnit *hu, Decl opdef,
                         const Node *np, const Node **gnodes, GParam **gps, uint32_t *ngp,
                         CollectPK **pk, uint32_t *npk) {
    GParamKind k;
    DefKind dk;
    HirDef *pd;
    uint32_t idx = *ngp;

    if (np->kind == NK_GPARAM) {
        k = np->aux == GP_CONST ? GP_CONST
          : np->aux == GP_LIFETIME ? GP_LIFETIME : GP_TYPE;
    } else if (collect_is_lifetime_param(s, np)) {
        k = GP_LIFETIME;
    } else {
        return;                        /* a value parameter */
    }
    dk = k == GP_CONST ? DK_CPARAM : k == GP_LIFETIME ? DK_LPARAM : DK_TPARAM;
    pd = hdef_new(s, dk, np->name, node_pos(np), hu);
    pd->ast = np;
    if (k == GP_CONST && np->a)
        pd->as.local.ty = hir_type(s, sc, np->a);
    scope_declare(sc, pd);
    {
        GParam *nv = arena_alloc(g->ar, (size_t)(idx + 1) * sizeof *nv);
        CollectPK *pv = arena_alloc(g->ar, (size_t)(*npk + 1) * sizeof *pv);

        if (idx)
            memcpy(nv, *gps, (size_t)idx * sizeof *nv);
        if (*npk)
            memcpy(pv, *pk, (size_t)*npk * sizeof *pv);
        memset(&nv[idx], 0, sizeof nv[idx]);
        nv[idx].name = np->name;
        nv[idx].kind = k;
        gnodes[idx] = np;
        pv[*npk].def = pd;
        pv[*npk].owner = opdef;
        pv[*npk].idx = idx;
        *gps = nv;
        *pk = pv;
        *ngp = idx + 1;
        *npk = *npk + 1;
    }
}

static void build_op(GenCtx *g, Sema *s, Tc *tc, HirUnit *hu, const HirDef *reqd,
                     const Node *fn, const CollectPK *reqpk, uint32_t nreqpk, HirScope *rsc,
                     ReqOp *out) {
    HirScope *sc = collect_scope(s, rsc);
    HirDef *opdef = hdef_new(s, DK_REQ_OP, fn->name, node_pos(fn), hu);
    const Node **gnodes;
    GParam *ogp = NULL;
    CollectPK *opk = NULL;
    uint32_t i, ngp = 0, npk = 0, nval = 0, k;
    CollectPK *comb;
    const Type **ptys;
    HirDef **vdefs;
    const Type *ret;
    Pred *wp = NULL;
    uint32_t nwp = 0;

    opdef->ast = fn;
    opdef->parent = (HirDef *)reqd;
    gnodes = arena_alloc(g->ar, (size_t)(fn->list.n + 1) * sizeof *gnodes);
    memset(gnodes, 0, (size_t)(fn->list.n + 1) * sizeof *gnodes);
    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];

        if (!p)
            continue;
        if (p->kind == NK_GPARAM) {
            op_add_param(g, s, sc, hu, genh_decl(opdef), p, gnodes, &ogp, &ngp,
                         &opk, &npk);
        } else if (p->kind == NK_PARAM && collect_is_lifetime_param(s, p)) {
            op_add_param(g, s, sc, hu, genh_decl(opdef), p, gnodes, &ogp, &ngp,
                         &opk, &npk);
        } else if (p->kind == NK_PARAM) {
            nval++;
        }
    }
    comb = arena_alloc(g->ar, (size_t)(nreqpk + npk + 1) * sizeof *comb);
    if (nreqpk)
        memcpy(comb, reqpk, (size_t)nreqpk * sizeof *comb);
    if (npk)
        memcpy(comb + nreqpk, opk, (size_t)npk * sizeof *comb);
    for (k = 0; k < ngp; k++) {
        const HirDef *pd = opk ? opk[k].def : NULL;

        if (pd && ogp[k].kind == GP_CONST && pd->as.local.ty)
            ogp[k].cty = collect_rekey(g, ty_elab(tc, pd->as.local.ty, TYOF_LOCAL),
                                       comb, nreqpk + npk);
    }
    collect_outlives(g, gnodes, ngp, ogp);
    /* the value parameters are named in the operation's own scope so that a
       `requires`/`typeof` expression can mention them (Requirement 35) */
    ptys = nval ? arena_alloc(g->ar, (size_t)nval * sizeof *ptys) : NULL;
    vdefs = nval ? arena_alloc(g->ar, (size_t)nval * sizeof *vdefs) : NULL;
    k = 0;
    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];
        HirDef *vd = NULL;

        if (!p || p->kind != NK_PARAM || collect_is_lifetime_param(s, p))
            continue;
        if (p->name) {
            vd = hdef_new(s, DK_PARAM, p->name, node_pos(p), hu);
            vd->ast = p;
            vd->parent = opdef;
            scope_declare(sc, vd);
        }
        if (k < nval)
            vdefs[k++] = vd;
    }
    /* Elaborate in parameter order so an earlier parameter's type is known to
       a later `typeof` operand. */
    k = 0;
    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];
        const Type *t;

        if (!p || p->kind != NK_PARAM || collect_is_lifetime_param(s, p))
            continue;
        t = collect_ast_type(g, s, sc, p->a, comb, nreqpk + npk, TYOF_LOCAL);
        if (!t)
            t = ty_err(g->tc);
        if (k < nval) {
            if (vdefs[k] && vdefs[k]->kind == DK_PARAM && p->a)
                vdefs[k]->ty = t;
            ptys[k++] = t;
        }
    }
    /* the operation's own `where` (Q175) */
    collect_ast_where(g, s, sc, fn->d, comb, nreqpk + npk, &wp, &nwp);
    ret = fn->b ? collect_ast_type(g, s, sc, fn->b, comb, nreqpk + npk, TYOF_LOCAL)
                : ty_prim(g->tc, P_VOID);
    memset(out, 0, sizeof *out);
    out->name = fn->name;
    out->def = genh_decl(opdef);
    out->gen.owner = genh_decl(opdef);
    out->gen.params = ogp;
    out->gen.nparams = ngp;
    out->gen.where = wp;
    out->gen.nwhere = nwp;
    out->sig = ty_fn(g->tc, ptys, k, ret ? ret : ty_err(g->tc), 0);
    out->self = self_mode_of(s, fn);
    out->has_requires = has_contract(fn, CT_REQUIRES);
    out->contracts = fn;               /* opaque: its list2 holds the NK_CONTRACT nodes */
    out->at = node_pos(fn);
}

/* ---- one source requirement ---- */

static ReqId collect_source(GenCtx *g, const HirDef *d, HirUnit *hu) {
    Sema *s = collect_sema(g);
    Tc *tc = collect_tc(g);
    HirScope *sc = collect_scope(s, hu->scope);
    GParam *gps = NULL;
    CollectPK *pk = NULL;
    uint32_t ngp = 0, npk = 0, npreds = 0, np = 0, nl = 0, i;
    Req r;
    Req *rr;
    ReqId id;
    Pred *preds = NULL;
    Env *env;
    void *genv0;
    const Env *curenv0;
    HirUnit *u0;
    HirDef *f0;
    const Node *ast = d->ast;
    ReqOp *ops;
    ReqLaw *laws;

    tc_push(tc, hu, NULL, &u0, &f0);
    collect_ast_generics(g, s, sc, genh_decl(d), ast->a, &gps, &ngp, &pk, &npk);
    memset(&r, 0, sizeof r);
    r.def = genh_decl(d);
    r.name = d->name;
    r.unit = (Unit)hu;
    r.at = d->pos;
    r.gen.owner = r.def;
    r.gen.params = gps;
    r.gen.nparams = ngp;
    /* Add before the prerequisites are resolved: a prerequisite chain that
       names this requirement again finds the id and terminates (reports
       the cycle). */
    id = req_add(g, &r);
    rr = (Req *)req_get(g, id);
    collect_ast_where(g, s, sc, ast->b, pk, npk, &preds, &npreds);
    rr->gen.where = preds;
    rr->gen.nwhere = npreds;

    /* Requirement 35: the requirement's Env around every operation signature. */
    env = env_new(g, &rr->gen);
    genv0 = tc_genv(tc);
    curenv0 = gen_env(g);
    tc_set_genv(tc, env);
    gen_set_env(g, env);

    for (i = 0; i < ast->list.n; i++) {
        const Node *m = ast->list.v[i];

        if (!m)
            continue;
        if (m->kind == NK_FN)
            np++;
        else if (m->kind == NK_LAW)
            nl++;
    }
    ops = np ? arena_alloc(g->ar, (size_t)np * sizeof *ops) : NULL;
    laws = nl ? arena_alloc(g->ar, (size_t)nl * sizeof *laws) : NULL;
    np = nl = 0;
    for (i = 0; i < ast->list.n; i++) {
        const Node *m = ast->list.v[i];
        uint32_t k;

        if (!m)
            continue;
        if (m->kind == NK_FN) {
            build_op(g, s, tc, hu, d, m, pk, npk, sc, &ops[np++]);
            rr->ops = ops;
            rr->nops = np;
        } else if (m->kind == NK_LAW) {
            HirDef *ld = hdef_new(s, DK_LAW, m->name, node_pos(m), hu);

            ld->ast = m;
            ld->parent = (HirDef *)d;
            memset(&laws[nl], 0, sizeof laws[nl]);
            /* the law's parameters are ordinary `params` (NK_PARAM list) */
            for (k = 0; k < m->list.n; k++)
                if (m->list.v[k])
                    laws[nl].nparams++;
            laws[nl].name = m->name;
            laws[nl].def = genh_decl(ld);
            laws[nl].hir = m;
            laws[nl].at = node_pos(m);
            nl++;
            rr->laws = laws;
            rr->nlaws = nl;
        }
    }
    tc_set_genv(tc, genv0);
    gen_set_env(g, curenv0);
    tc_pop(tc, u0, f0);
    gen_def(g, r.def, &rr->gen);
    (void)req_bind_known(g, id);
    return id;
}

ReqId gen_collect_req(GenCtx *g, Decl req_decl) {
    const HirDef *d = genh_def(req_decl);
    HirUnit *hu;
    ReqId id;

    if (!g || !d || d->kind != DK_REQ)
        return 0;
    /* An interface import resolves to a stub declaration; the source
       declaration is the canonical identity of the requirement (RS-1). */
    d = genh_canon_def(d);
    req_decl = genh_decl(d);
    id = req_by_decl(g, req_decl);
    if (id)
        return id;
    if (!collect_sema(g) || !collect_tc(g))
        return 0;
    hu = (HirUnit *)genh_decl_unit(d);
    if (!hu)
        return 0;
    if (genh_has_ast(d))
        return collect_source(g, d, hu);
    return collect_imported(g, d, hu);
}

uint32_t req_collect_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    uint32_t i, n = 0;

    if (!g || !hu || !collect_sema(g) || !collect_tc(g))
        return 0;
    for (i = 0; i < hu->items.n; i++) {
        const HirDef *d = hu->items.v[i];

        if (!d || d->kind != DK_REQ)
            continue;
        if (gen_collect_req(g, genh_decl(d)))
            n++;
    }
    return n;
}
