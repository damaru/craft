#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/gen_hir.h"
#include "sema/traits.h"

/* M4b B07: well-formedness of written types (Requirement 15, Q156,
   generics.md §1, §3).

   A type expression `S(A1, ..., An)` must meet S's declaration `where`
   clause after substituting the arguments.  Concrete arguments are answered
   by the satisfaction table (`req_resolve`; a failure is `diag_unsat`'s
   E505); abstract arguments only by the definition's environment (`env_has`,
   Requirement 14) - the E505 carries the "restate the constraint" hint,
   because an implied bound of S holds only inside S's own methods and in
   satisfactions whose first argument is S(params) (Q156).  A holder type
   propagates the constraint through its fields: `wf_check_unit` checks the
   fields and variant payloads of every declaration in the unit, and the
   parameter and result types of every declared function, method and foreign
   function, each with the declaration's own environment (a method of `S`
   carries `S`'s implied bounds); `wf_note`/`wf_drain` are the queued form
   for expression sites and bodies after collection (Key decision 7).

   An instantiation of a generic union is additionally checked against the
   untagged-union field rules of generics.md §3; a violating field is E505
   naming the field and the reason (`wf_union_field_violation` is shared with
   B12's declaration-level check of a non-generic union). */

typedef struct WfEnt {
    const Env *e;
    const Type *t;
    Pos at;
    WfWhere where;
} WfEnt;

struct WfQueue {
    WfEnt *v;
    uint32_t n, head, cap;
};

/* ---- small spelling helpers ---- */

static const char *decl_name(GenCtx *g, Decl d) {
    Sym s;

    if (!g || !g->tc || !d || !g->host.decl_name)
        return "?";
    s = g->host.decl_name(g->host.ud, d);
    return s ? tyctx_sym_str(g->tc, s) : "?";
}

static const char *type_spelling(GenCtx *g, const Type *t, char *buf, size_t n) {
    if (!g || !g->tc || !t) {
        if (n) {
            buf[0] = '?';
            buf[n > 1 ? 1 : 0] = '\0';
        }
        return buf;
    }
    ty_str_buf(g->tc, t, buf, n);
    return buf;
}

/* ---- the substitution of an ADT application into its Generics ---- */

/* Binds the application's arguments into `sb` under the parameter indices of
   `gen` (the M4a convention of env.c: the owner is `gen->owner` and the index
   is the position in the full parameter list).  Named region parameters are
   also bound, so a predicate carrying a lifetime substitutes. */
static void subst_app(GenCtx *g, Subst *sb, const Generics *gen, const Type *adt) {
    const HirDef *hd = genh_def(adt->decl);
    const HirDefs *hp = hd ? genh_gparams(hd) : NULL;
    uint32_t i, ti = 0, ri = 0, ci = 0;

    subst_init(sb, g->ar);
    if (!gen || !adt)
        return;
    for (i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];
        TyArg v;
        bool has = false;
        uint32_t kidx;

        memset(&v, 0, sizeof v);
        kidx = p->kind == GP_LIFETIME ? ri : p->kind == GP_CONST ? ci : ti;
        switch (p->kind) {
        case GP_TYPE:
            if (ti < adt->n && adt->kids && adt->kids[ti]) {
                v.k = TA_TYPE;
                v.ty = adt->kids[ti];
                has = true;
            }
            ti++;
            break;
        case GP_LIFETIME:
            if (ri < adt->nrg && adt->rgs && adt->rgs[ri]) {
                const Region *from = region_named(g->tc, p->name, ri);

                v.k = TA_REGION;
                v.rg = adt->rgs[ri];
                has = true;
                if (from)
                    subst_bind_rg(sb, from, v.rg);
            }
            ri++;
            break;
        case GP_CONST:
            if (ci < adt->nct && adt->cargs && adt->cargs[ci]) {
                v.k = TA_TERM;
                v.term = adt->cargs[ci];
                has = true;
            }
            ci++;
            break;
        default:
            break;
        }
        if (!has)
            continue;
        /* M4a keys a TY_PARAM by its owner declaration and the position in
           the full parameter list; M3's elaborated field and signature types
           key it by the parameter declaration and the index among its kind.
           Binding both lets a predicate built in either form substitute. */
        subst_bind(sb, gen->owner, i, v);
        if (hp && i < hp->n)
            subst_bind(sb, genh_decl(hp->v[i]), kidx, v);
    }
}

/* The environment facts built by collect_gen key a parameter in the M4a
   owner form, while an elaborated field type carries M3's parameter-declaration
   key.  Compare the predicate in the environment's own keying as a fallback. */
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

/* ---- untagged union field rules (generics.md §3) ---- */

static const char *union_bad(GenCtx *g, const Type *t, int depth);

static bool adt_has_drop(GenCtx *g, const Type *t) {
    ReqId r = req_known(g, PR_DROP);
    SatList l;
    uint32_t i;

    if (!r && g->host.wk) {
        Decl d = g->host.wk(g->host.ud, (uint32_t)PR_DROP);

        if (d)
            r = req_by_decl(g, d);
    }
    if (!r)
        return false;
    l = sattab_candidates(g, r, t);
    for (i = 0; i < l.n; i++) {
        const Sat *s = sat_get(g, l.ids[i]);
        Subst sb;

        if (!s || !s->nargs || !s->args || !s->args[0])
            continue;
        subst_init(&sb, g->ar);
        if (ty_match(g->tc, s->args[0], t, s->def, &sb))
            return true;
    }
    return false;
}

static const char *union_bad_adt(GenCtx *g, const Type *t, int depth) {
    const TyHost *h;
    uint32_t i, n;

    if (ty_needs_drop(g->tc, t) || adt_has_drop(g, t))
        return "a type that needs a drop";
    if (ty_is_gc_carrying(g->tc, t))
        return "a GC-carrying type";
    if (!ty_is_copy(g->tc, t))
        return "a type that is not `Copy`";
    h = tyctx_host(g->tc);
    if (!h || !h->nfields || !h->field)
        return NULL;
    n = h->nfields(h->self, t);
    for (i = 0; i < n; i++) {
        const Type *f = h->field(h->self, t, i);
        const char *bad = union_bad(g, f, depth + 1);

        if (bad)
            return bad;
    }
    return NULL;
}

static const char *union_bad(GenCtx *g, const Type *t, int depth) {
    uint32_t i;

    t = ty_prune(t);
    if (!t || depth > 16)
        return NULL;
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_PTR:
    case TY_FN:
    case TY_MASK:
    case TY_VAR:
    case TY_PARAM:                  /* constrained `Copy` by the union's where */
        return NULL;
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
        return "a borrow";
    case TY_GC:
        return "a `gc` type";
    case TY_DYN:
        return "a trait object";
    case TY_OWN:
        return "an `own` type";
    case TY_CONST:
    case TY_ARRAY:
    case TY_VEC:
        return union_bad(g, t->elem, depth + 1);
    case TY_TUPLE:
        for (i = 0; i < t->n; i++) {
            const char *bad = union_bad(g, t->kids[i], depth + 1);

            if (bad)
                return bad;
        }
        return NULL;
    case TY_ADT:
        return union_bad_adt(g, t, depth);
    default:
        return NULL;
    }
}

const char *wf_union_field_violation(GenCtx *g, const Type *t) {
    if (!g || !g->tc)
        return NULL;
    return union_bad(g, t, 0);
}

/* ---- one declaration's `where` substituted with an application's args ---- */

static bool has_param_rec(const Type *t) {
    return t && (t->flags & (TF_HAS_PARAM | TF_HAS_VAR | TF_HAS_ERR)) != 0;
}

static uint32_t check_app(GenCtx *g, const Env *e, const Type *adt, Pos at, int depth) {
    const Generics *gen = gen_of(g, adt->decl);
    const char *dn = decl_name(g, adt->decl);
    uint32_t errs = 0;
    uint32_t i, j;

    if (gen && gen->nwhere) {
        Subst sb;

        subst_app(g, &sb, gen, adt);
        for (i = 0; i < gen->nwhere; i++) {
            const Pred *p = &gen->where[i];
            Pred sp;
            const Type *args[8];
            const Type **ap = args;
            bool has_param = false, has_unknown = false, has_err = false;

            if (!p->req)
                continue;
            sp.req = p->req;
            sp.nargs = p->nargs;
            sp.at = p->at;
            if (p->nargs > 8)
                ap = arena_alloc(g->ar, (size_t)p->nargs * sizeof *ap);
            sp.args = ap;
            for (j = 0; j < p->nargs; j++) {
                const Type *a = p->args[j] ? ty_apply(g->tc, p->args[j], &sb) : NULL;

                ap[j] = a;
                if (!a || a->kind == TY_ERR || (a->flags & TF_HAS_ERR)) {
                    has_err = true;
                } else if (a->kind == TY_VAR || (a->flags & TF_HAS_VAR)) {
                    has_unknown = true;
                } else if (has_param_rec(a)) {
                    has_param = true;
                }
            }
            if (has_err || has_unknown)
                continue;
            if (!has_param) {
                Resolution res = req_resolve(g, e, sp.req, ap, sp.nargs, RM_STRICT);

                if (res.kind != RES_FOUND && res.kind != RES_ASSUMED &&
                    res.kind != RES_BUILTIN) {
                    char why[256];

                    snprintf(why, sizeof why,
                             "required by the `where` clause of `%s`", dn);
                    errs += diag_unsat(g, at, &res, sp.req, ap, sp.nargs, why);
                }
            } else {
                bool ok = env_has(g, e, sp.req, ap, sp.nargs);

                if (!ok && e && e->gen && e->gen->nparams) {
                    const Type *norm[8];
                    const Type **np = norm;
                    bool all = true;

                    if (sp.nargs > 8)
                        np = arena_alloc(g->ar, (size_t)sp.nargs * sizeof *np);
                    for (j = 0; j < sp.nargs; j++) {
                        np[j] = normalize_arg(g, e, ap[j]);
                        if (np[j] != ap[j])
                            all = false;
                    }
                    if (!all)
                        ok = env_has(g, e, sp.req, np, sp.nargs);
                }
                if (!ok) {
                    char tb[256];
                    const char *what = gen_fmt_pred(g, &sp);
                    DiagId id;

                    (void)type_spelling(g, adt, tb, sizeof tb);
                    if (g->dg) {
                        id = diag_add(g->dg, SEV_ERROR, E_505, at,
                                      "no satisfaction of %s: `%s` requires it for `%s`",
                                      what, dn, tb);
                        diag_note(g->dg, id, p->at,
                                  "the `where` clause of `%s` is `%s`", dn, what);
                        diag_note(g->dg, id, at,
                                  "the implied bound of `%s` holds only inside its own methods "
                                  "and satisfactions whose first argument is `%s(...)`; restate "
                                  "`%s` in the `where` clause", dn, dn, what);
                    }
                    errs++;
                }
            }
        }
    }

    /* A generic union's fields are checked at each instantiation; a field
       violating the untagged-union rules is E505 naming the field.  When a
       `where` predicate already failed, stay quiet about the fields that the
       same substitution made ill-formed. */
    if (!errs && depth <= 16 && adt->decl) {
        const HirDef *hd = genh_def(adt->decl);

        if (hd && hd->kind == DK_UNION && gen && gen->nparams > 0) {
            const TyHost *h = tyctx_host(g->tc);

            if (h && h->nfields && h->field && h->field_name) {
                uint32_t n = h->nfields(h->self, adt);

                for (i = 0; i < n; i++) {
                    const Type *ft = h->field(h->self, adt, i);
                    const char *bad = wf_union_field_violation(g, ft);

                    if (!bad)
                        continue;
                    {
                        char tb[256], ub[256];
                        Sym fn = h->field_name(h->self, adt->decl, i);
                        const char *fname = fn ? tyctx_sym_str(g->tc, fn) : "?";

                        (void)type_spelling(g, ft, tb, sizeof tb);
                        (void)type_spelling(g, adt, ub, sizeof ub);
                        if (g->dg) {
                            DiagId id = diag_add(g->dg, SEV_ERROR, E_505, at,
                                "field `%s` of union instantiation `%s` has type `%s`, which an "
                                "untagged union may not hold: %s", fname, ub, tb, bad);

                            diag_note(g->dg, id, hd->pos,
                                      "the field rules of generics.md §3 apply to every "
                                      "instantiation of a generic union");
                        }
                        errs++;
                    }
                }
            }
        }
    }
    return errs;
}

/* Walk the written type expression: every ADT application is checked, and
   its type arguments are checked in turn. */
static uint32_t walk_type(GenCtx *g, const Env *e, const Type *t, Pos at,
                          WfWhere where, int depth) {
    uint32_t errs = 0;
    uint32_t i;

    (void)where;
    t = ty_prune(t);
    if (!t || depth > 64)
        return 0;
    if (t->kind == TY_ERR || (t->flags & TF_HAS_ERR))
        return 0;
    switch (t->kind) {
    case TY_ADT:
        errs += check_app(g, e, t, at, depth);
        for (i = 0; i < t->n; i++)
            if (t->kids && t->kids[i])
                errs += walk_type(g, e, t->kids[i], at, where, depth + 1);
        break;
    case TY_DYN:
        for (i = 0; i < t->n; i++)
            if (t->kids && t->kids[i])
                errs += walk_type(g, e, t->kids[i], at, where, depth + 1);
        break;
    case TY_TUPLE:
        for (i = 0; i < t->n; i++)
            if (t->kids && t->kids[i])
                errs += walk_type(g, e, t->kids[i], at, where, depth + 1);
        break;
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (t->kids && t->kids[i])
                errs += walk_type(g, e, t->kids[i], at, where, depth + 1);
        errs += walk_type(g, e, t->elem, at, where, depth + 1);
        break;
    case TY_PTR:
    case TY_CONST:
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
    case TY_VEC:
        errs += walk_type(g, e, t->elem, at, where, depth + 1);
        break;
    default:
        break;
    }
    return errs;
}

uint32_t wf_check(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where) {
    if (!g || !g->tc || !t)
        return 0;
    return walk_type(g, e, t, at, where, 0);
}

/* ---- the queue ---- */

static WfQueue *wfq_of(GenCtx *g) {
    if (g->wfq)
        return g->wfq;
    g->wfq = arena_alloc(g->ar, sizeof *g->wfq);
    memset(g->wfq, 0, sizeof *g->wfq);
    return g->wfq;
}

static void wfq_grow(GenCtx *g, WfQueue *q) {
    uint32_t live = q->n - q->head;
    uint32_t cap = q->cap ? q->cap * 2u : 16u;
    WfEnt *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

    if (live)
        memcpy(nv, q->v + q->head, (size_t)live * sizeof *nv);
    q->v = nv;
    q->head = 0;
    q->n = live;
    q->cap = cap;
}

void wf_note(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where) {
    WfQueue *q;

    if (!g || !t)
        return;
    q = wfq_of(g);
    if (q->n == q->cap)
        wfq_grow(g, q);
    q->v[q->n].e = e;
    q->v[q->n].t = t;
    q->v[q->n].at = at;
    q->v[q->n].where = where;
    q->n++;
}

uint32_t wf_drain(GenCtx *g) {
    WfQueue *q = g ? g->wfq : NULL;
    uint32_t errs = 0;

    if (!g || !q)
        return 0;
    while (q->head < q->n) {
        WfEnt ent = q->v[q->head++];

        errs += wf_check(g, ent.e, ent.t, ent.at, ent.where);
    }
    q->head = 0;
    q->n = 0;
    return errs;
}

/* ---- declaration-level propagation through fields and payloads ---- */

static uint32_t check_fields(GenCtx *g, const HirDef *d, const Env *e) {
    uint32_t errs = 0;
    uint32_t i;

    if (!g || !d)
        return 0;
    if (d->kind == DK_STRUCT || d->kind == DK_UNION) {
        for (i = 0; i < d->as.agg.fields.n; i++) {
            const HirDef *f = d->as.agg.fields.v[i];
            const Type *ft;

            if (!f)
                continue;
            ft = f->ty;
            if (!ft && f->as.field.ty)
                ft = f->as.field.ty->ty;
            if (ft)
                errs += wf_check(g, e, ft, f->pos, WF_FIELD);
        }
    } else if (d->kind == DK_ENUM) {
        for (i = 0; i < d->as.en.variants.n; i++) {
            const HirDef *v = d->as.en.variants.v[i];
            uint32_t k;

            if (!v)
                continue;
            for (k = 0; k < v->as.variant.payload.n; k++) {
                const HirTy *p = v->as.variant.payload.v[k];

                if (p && p->ty)
                    errs += wf_check(g, e, p->ty, p->pos, WF_FIELD);
            }
        }
    }
    return errs;
}

/* The written parameter and result types of one declared function, method or
   foreign function, checked with the declaration's own environment (Q156).
   The environment of a method of `S` carries `S`'s implied bounds, so
   `fn Cell(T: type).get(self: ref(Cell(T)))` needs no restated `where`,
   while an arbitrary function naming `Cell(T)` does. */
static uint32_t check_sig(GenCtx *g, const HirDef *d, const Env *e) {
    uint32_t errs = 0;
    uint32_t i;

    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *p = d->as.fn.params.v[i];
        const HirTy *pt;
        const Type *ty;

        if (!p || p->kind != DK_PARAM)
            continue;
        pt = p->as.local.ty;
        ty = p->ty ? p->ty : (pt ? pt->ty : NULL);
        if (ty)
            errs += wf_check(g, e, ty, pt ? pt->pos : p->pos, WF_SIGNATURE);
    }
    if (d->as.fn.ret && d->as.fn.ret->ty)
        errs += wf_check(g, e, d->as.fn.ret->ty, d->as.fn.ret->pos, WF_SIGNATURE);
    return errs;
}

static uint32_t check_sig_decl(GenCtx *g, const HirDef *d) {
    Env *e = gen_body_env(g, genh_decl(d));   /* the declaration's own where + implied */

    return check_sig(g, d, e);
}

/* A private declaration is in both `items` and `hidden`; its signature is
   checked once, in the `items` pass. */
static bool in_items(const HirUnit *hu, const HirDef *d) {
    uint32_t i;

    for (i = 0; i < hu->items.n; i++)
        if (hu->items.v[i] == d)
            return true;
    return false;
}

uint32_t wf_check_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    uint32_t errs = 0;
    uint32_t i;
    uint32_t pass;

    if (!g || !g->tc || !hu)
        return 0;
    for (pass = 0; pass < 2; pass++) {
        const HirDefs *ds = pass == 0 ? &hu->items : &hu->hidden;

        for (i = 0; i < ds->n; i++) {
            const HirDef *d = ds->v[i];
            const Generics *gen;
            Env *e;

            if (!d)
                continue;
            if (d->kind == DK_FN || d->kind == DK_METHOD || d->kind == DK_FOREIGN_FN) {
                if (pass == 0 || !in_items(hu, d))
                    errs += check_sig_decl(g, d);
                continue;
            }
            if (d->kind != DK_STRUCT && d->kind != DK_UNION && d->kind != DK_ENUM)
                continue;
            /* A private aggregate is in both `items` and `hidden`; its fields
               are checked once, in the `items` pass (ISS-680 SW-3). */
            if (pass == 1 && in_items(hu, d))
                continue;
            gen = gen_of(g, genh_decl(d));
            e = env_new(g, gen);
            errs += check_fields(g, d, e);
        }
    }
    return errs;
}
