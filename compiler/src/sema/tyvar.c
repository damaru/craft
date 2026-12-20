#include "sema/types.h"

#include "sema/tyintern.h"

/* TY_VAR nodes are deliberately not hash-consed: two calls to ty_var produce two
   distinct variables even when their fields match.  The Type record lives in the
   arena and mutates through TyVar.bound, so it must never be shared. */
const Type *ty_var(TyCtx *tc, VarKind vk, Pos origin, bool scheme) {
    TyIntern *ti = tyctx_intern(tc);
    TyVar *v = arena_alloc(ti->arena, sizeof *v);
    Type *t = arena_alloc(ti->arena, sizeof *t);

    v->id = ti->next_var_id++;
    v->vk = vk;
    v->bound = NULL;
    v->origin = origin;
    v->scheme = scheme;
    t->kind = TY_VAR;
    t->id = tyintern_fresh_id(ti);
    t->flags = TF_HAS_VAR;
    t->var = v;
    t->shape = t;
    return t;
}

const Type *ty_prune(const Type *t) {
    while (t && t->kind == TY_VAR && t->var && t->var->bound)
        t = t->var->bound;
    return t;
}

static const Type *zonk(TyCtx *tc, const Type *t) {
    const Type *p = ty_prune(t);
    const Type **kids;
    TyIntern *ti = tyctx_intern(tc);
    Type n;

    if (p != t)
        return zonk(tc, p);
    if (t->kind == TY_VAR || !(t->flags & TF_HAS_VAR))
        return t;
    n = *t;
    n.id = 0;
    n.flags = 0;
    n.shape = NULL;
    if (t->elem)
        n.elem = zonk(tc, t->elem);
    if (t->kids && t->n) {
        kids = arena_alloc(ti->arena, (size_t)t->n * sizeof *kids);
        for (uint32_t i = 0; i < t->n; i++)
            kids[i] = zonk(tc, t->kids[i]);
        n.kids = kids;
    }
    if (t->len)
        n.len = cterm_prune(tc, t->len);
    if (t->cargs && t->nct) {
        const ConstTerm **cs = arena_alloc(ti->arena, (size_t)t->nct * sizeof *cs);

        for (uint32_t i = 0; i < t->nct; i++)
            cs[i] = cterm_prune(tc, t->cargs[i]);
        n.cargs = (const ConstTerm *const *)cs;
    }
    return tyintern_type(ti, &n);
}

const Type *ty_zonk(TyCtx *tc, const Type *t) {
    if (!t)
        return NULL;
    return zonk(tc, t);
}

static bool occurs(const Type *v, const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    if (t == v)
        return true;
    if (t->kind == TY_VAR || !(t->flags & TF_HAS_VAR))
        return false;
    if (t->elem && occurs(v, t->elem))
        return true;
    for (uint32_t i = 0; t->kids && i < t->n; i++)
        if (occurs(v, t->kids[i]))
            return true;
    return false;
}

bool ty_occurs(const Type *var, const Type *t) {
    if (!var || !t)
        return false;
    var = ty_prune(var);
    if (!var || var->kind != TY_VAR)
        return false;
    return occurs(var, t);
}
