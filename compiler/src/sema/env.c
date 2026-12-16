#include <string.h>

#include "sema/reqs.h"

/* M4a A16: the assumption environment of one definition (Requirement 14,
   language §9.8, Q156).

   A generic body may use an operation of an abstract type only when the
   requirement that declares it is in the environment.  The environment is the
   definition's own `where` predicates, their prerequisite closure
   (`Hash(K)` implies `Eq(K)` implies `PartialEq(K)`), and - added by the
   caller, because only the caller knows which definition this is - the implied
   bounds of the type whose own method or satisfaction it is
   (`env_add_implied`: the `where` of `S(params)`, substituted with the
   application's arguments).

   Facts are compared region-erased: `H.2` ignores lifetimes and so does every
   other rule about requirements, so `ref(a, T): PartialEq` and
   `ref(b, T): PartialEq` are the same fact.  `ty_erase` gives exactly that
   (`Type.shape`), and Key decision 1 makes it pointer equality. */

static bool pred_same(const Pred *a, const Pred *b) {
    uint32_t i;

    if (a->req != b->req || a->nargs != b->nargs)
        return false;
    for (i = 0; i < a->nargs; i++) {
        const Type *x = a->args[i], *y = b->args[i];

        if (x == y)
            continue;
        if (!x || !y || ty_erase(x) != ty_erase(y))
            return false;
    }
    return true;
}

static bool env_has_pred(const Env *e, const Pred *p) {
    uint32_t i;

    for (i = 0; i < e->nfacts; i++)
        if (pred_same(&e->facts[i], p))
            return true;
    return false;
}

static void env_push(GenCtx *g, Env *e, const Pred *p) {
    uint32_t cap = e->nfacts + 1;
    Pred *nf;

    if (env_has_pred(e, p))
        return;
    nf = arena_alloc(g->ar, (size_t)cap * sizeof *nf);
    if (e->nfacts)
        memcpy(nf, e->facts, (size_t)e->nfacts * sizeof *nf);
    nf[e->nfacts++] = *p;
    e->facts = nf;
}

void env_add(GenCtx *g, Env *e, const Pred *p) {
    Pred *closure;
    uint32_t i, n;

    if (!e || !p || !p->req)
        return;
    env_push(g, e, p);
    /* The prerequisite closure of this one predicate, substituted with the
       same arguments (Requirement 14, rules.md B.3: `where` is a premise
       chain).  req_closure already deduplicates within its own answer. */
    n = req_closure(g, p->req, p->args, p->nargs, &closure);
    for (i = 0; i < n; i++)
        env_push(g, e, &closure[i]);
}

Env *env_new(GenCtx *g, const Generics *gen) {
    Env *e = arena_alloc(g->ar, sizeof *e);
    uint32_t i;

    memset(e, 0, sizeof *e);
    e->gen = gen;
    if (!gen)
        return e;
    for (i = 0; i < gen->nwhere; i++)
        env_add(g, e, &gen->where[i]);
    return e;
}

/* Add S's `where` (substituted with the application's arguments) for one
   application `S(args...)`, without claiming `S` as the definition's own
   type (`Env.self_adt`). */
static void add_implied_app(GenCtx *g, Env *e, const Type *adt_app) {
    const Generics *ag;
    Subst sb;
    uint32_t i, ti = 0, ri = 0, ci = 0;

    if (!e || !adt_app)
        return;
    adt_app = ty_prune(adt_app);
    if (!adt_app || adt_app->kind != TY_ADT || !adt_app->decl)
        return;
    ag = gen_of(g, adt_app->decl);
    if (!ag || !ag->nwhere)
        return;

    subst_init(&sb, g->ar);
    for (i = 0; i < ag->nparams; i++) {
        TyArg v;

        memset(&v, 0, sizeof v);
        switch (ag->params[i].kind) {
        case GP_TYPE:
            if (ti >= adt_app->n || !adt_app->kids[ti])
                continue;
            v.k = TA_TYPE;
            v.ty = adt_app->kids[ti++];
            break;
        case GP_LIFETIME:
            if (ri >= adt_app->nrg || !adt_app->rgs[ri])
                continue;
            v.k = TA_REGION;
            v.rg = adt_app->rgs[ri++];
            break;
        case GP_CONST:
            if (ci >= adt_app->nct || !adt_app->cargs[ci])
                continue;
            v.k = TA_TERM;
            v.term = adt_app->cargs[ci++];
            break;
        }
        subst_bind(&sb, ag->owner, i, v);
    }
    for (i = 0; i < ag->nwhere; i++) {
        const Pred *p = &ag->where[i];
        Pred np;
        const Type **na = NULL;
        uint32_t j;

        np.req = p->req;
        np.nargs = p->nargs;
        np.at = p->at;
        if (p->nargs) {
            na = arena_alloc(g->ar, (size_t)p->nargs * sizeof *na);
            for (j = 0; j < p->nargs; j++)
                na[j] = p->args[j] ? ty_apply(g->tc, p->args[j], &sb) : NULL;
        }
        np.args = na;
        env_add(g, e, &np);
    }
}

/* Q156 (ISS-683): every type constructor application `S(args...)` anywhere
   in a type expression contributes S's `where` clause as an implied bound,
   recursively through the type arguments (`Option(Map(K, V))` implies
   `Hash(K)` and `Eq(K)`).  Also through the type constructors that wrap an
   element (`ref(a, S(T))`, `[]S(T)`, tuples, function types, `dyn_ref`). */
static void add_implied_rec(GenCtx *g, Env *e, const Type *t, int depth) {
    uint32_t i;

    t = ty_prune(t);
    if (!t || depth > 32)
        return;
    switch (t->kind) {
    case TY_ADT:
        add_implied_app(g, e, t);
        for (i = 0; t->kids && i < t->n; i++)
            add_implied_rec(g, e, t->kids[i], depth + 1);
        break;
    case TY_DYN:
    case TY_TUPLE:
        for (i = 0; t->kids && i < t->n; i++)
            add_implied_rec(g, e, t->kids[i], depth + 1);
        break;
    case TY_FN:
        for (i = 0; t->kids && i < t->n; i++)
            add_implied_rec(g, e, t->kids[i], depth + 1);
        add_implied_rec(g, e, t->elem, depth + 1);
        break;
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
    case TY_PTR:
    case TY_CONST:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
    case TY_VEC:
        add_implied_rec(g, e, t->elem, depth + 1);
        break;
    default:
        break;
    }
}

void env_add_implied_type(GenCtx *g, Env *e, const Type *t) {
    if (!e || !t)
        return;
    add_implied_rec(g, e, t, 0);
}

void env_add_implied(GenCtx *g, Env *e, const Type *adt_app) {
    if (!e || !adt_app)
        return;
    adt_app = ty_prune(adt_app);
    if (!adt_app || adt_app->kind != TY_ADT || !adt_app->decl)
        return;
    e->self_adt = adt_app->decl;
    add_implied_app(g, e, adt_app);
}

bool env_has(const GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n) {
    Pred p;
    uint32_t i;

    if (!g || !e || !r)
        return false;
    p.req = r;
    p.args = (const Type **)args;             /* the environment never writes through it */
    p.nargs = n;
    p.at = (Pos){ 0, 0 };
    for (i = 0; i < e->nfacts; i++) {
        const Pred *f = &e->facts[i];

        if (f->req != r || f->nargs != n)
            continue;
        if (pred_same(f, &p))
            return true;
    }
    return false;
}
