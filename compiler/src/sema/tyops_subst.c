#include <string.h>

#include "sema/tyops.h"

/* M4a A06: substitution over a type.  A parameter is keyed by (decl, index),
   unlike M3's ty_subst, which keys by index alone: a requirement operation's
   signature mentions the requirement's parameters and the operation's own, and
   only the owner tells them apart (Key decision 2).  Simultaneous: a
   replacement is never walked again.  Named lifetimes are keyed by their
   interned Region; RG_STATIC, RG_ELIDED and RG_INFER are identity. */

static void subst_grow_types(Subst *s) {
    uint32_t cap = s->cap ? s->cap * 2u : 8u;
    SubstEnt *e = arena_alloc(s->ar, (size_t)cap * sizeof *e);

    if (s->e && s->n)
        memcpy(e, s->e, (size_t)s->n * sizeof *e);
    s->e = e;
    s->cap = cap;
}

static void subst_grow_rgs(Subst *s) {
    uint32_t cap = s->capr ? s->capr * 2u : 4u;
    RgEnt *r = arena_alloc(s->ar, (size_t)cap * sizeof *r);

    if (s->r && s->nr)
        memcpy(r, s->r, (size_t)s->nr * sizeof *r);
    s->r = r;
    s->capr = cap;
}

void subst_init(Subst *s, Arena *ar) {
    memset(s, 0, sizeof *s);
    s->ar = ar;
}

void subst_bind(Subst *s, Decl owner, uint32_t idx, TyArg v) {
    uint32_t i;

    for (i = 0; i < s->n; i++)
        if (s->e[i].owner == owner && s->e[i].idx == idx) {
            s->e[i].val = v;
            return;
        }
    if (s->n == s->cap)
        subst_grow_types(s);
    s->e[s->n].owner = owner;
    s->e[s->n].idx = idx;
    s->e[s->n].val = v;
    s->n++;
}

void subst_bind_rg(Subst *s, const Region *from, const Region *to) {
    uint32_t i;

    if (!from || !to)
        return;
    for (i = 0; i < s->nr; i++)
        if (s->r[i].from == from) {
            s->r[i].to = to;
            return;
        }
    if (s->nr == s->capr)
        subst_grow_rgs(s);
    s->r[s->nr].from = from;
    s->r[s->nr].to = to;
    s->nr++;
}

const TyArg *subst_get(const Subst *s, Decl owner, uint32_t idx) {
    uint32_t i;

    for (i = 0; i < s->n; i++)
        if (s->e[i].owner == owner && s->e[i].idx == idx)
            return &s->e[i].val;
    return NULL;
}

static const Region *apply_rg(const Subst *s, const Region *r) {
    uint32_t i;

    if (!r || r->k != RG_NAMED || !s)
        return r;
    for (i = 0; i < s->nr; i++)
        if (s->r[i].from == r)
            return s->r[i].to;
    return r;
}

static const ConstTerm *subst_lookup(void *ctx, const void *decl, uint32_t idx) {
    const Subst *s = ctx;
    const TyArg *v;

    if (!s)
        return NULL;
    v = subst_get(s, (Decl)decl, idx);
    if (!v || v->k != TA_TERM || !v->term)
        return NULL;
    return v->term;
}

static const ConstTerm *apply_ct(TyCtx *tc, const Subst *s, const ConstTerm *c) {
    if (!c)
        return c;
    c = cterm_prune(tc, c);
    if (!s)
        return c;
    return cterm_subst(tc, c, subst_lookup, (void *)s);
}

static const Type *const *apply_kids(TyCtx *tc, const Type *const *kids, uint32_t n, const Subst *s) {
    const Type **p;
    uint32_t i;
    bool same = true;

    if (!kids || !n)
        return kids;
    for (i = 0; i < n; i++)
        if (kids[i]->flags & TF_HAS_PARAM) {
            same = false;
            break;
        }
    if (same)
        return kids;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = ty_apply(tc, kids[i], s);
    return p;
}

static const Region *const *apply_rgs(TyCtx *tc, const Region *const *rgs, uint32_t n, const Subst *s) {
    const Region **p;
    uint32_t i;
    bool same = true;

    if (!rgs || !n)
        return rgs;
    for (i = 0; i < n; i++)
        if (apply_rg(s, rgs[i]) != rgs[i])
            same = false;
    if (same)
        return rgs;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = apply_rg(s, rgs[i]);
    return p;
}

static const ConstTerm *const *apply_cts(TyCtx *tc, const ConstTerm *const *cts, uint32_t n,
                                   const Subst *s) {
    const ConstTerm **p;
    uint32_t i;
    bool same = true;

    if (!cts || !n)
        return cts;
    for (i = 0; i < n; i++)
        if (apply_ct(tc, s, cts[i]) != cts[i])
            same = false;
    if (same)
        return cts;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = apply_ct(tc, s, cts[i]);
    return p;
}

const Type *ty_apply(TyCtx *tc, const Type *t, const Subst *s) {
    const TyArg *v;
    const Region *rg;

    if (!t)
        return NULL;
    if (!s)
        return t;

    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_VAR:
    case TY_COUNT:
        return t;

    case TY_PARAM:
        v = subst_get(s, (Decl)t->decl, t->idx);
        if (!v || v->k != TA_TYPE || !v->ty)
            return t;
        return v->ty;

    case TY_STR:
        rg = apply_rg(s, t->rg);
        return rg == t->rg ? t : ty_str(tc, rg);

    case TY_PTR:
        return ty_ptr(tc, ty_apply(tc, t->elem, s));
    case TY_CONST:
        return ty_const(tc, ty_apply(tc, t->elem, s));
    case TY_OWN:
        return ty_own(tc, ty_apply(tc, t->elem, s));
    case TY_GC:
        return ty_gc(tc, ty_apply(tc, t->elem, s));
    case TY_REF:
        return ty_ref(tc, apply_rg(s, t->rg), ty_apply(tc, t->elem, s));
    case TY_MUT:
        return ty_mut(tc, apply_rg(s, t->rg), ty_apply(tc, t->elem, s));
    case TY_SLICE:
        return ty_slice(tc, apply_rg(s, t->rg), ty_apply(tc, t->elem, s), false);
    case TY_SLICE_MUT:
        return ty_slice(tc, apply_rg(s, t->rg), ty_apply(tc, t->elem, s), true);
    case TY_ARRAY:
        return ty_array(tc, ty_apply(tc, t->elem, s), apply_ct(tc, s, t->len));
    case TY_VEC:
        return ty_vec(tc, ty_apply(tc, t->elem, s), apply_ct(tc, s, t->len));
    case TY_MASK:
        return ty_mask(tc, apply_ct(tc, s, t->len));
    case TY_TUPLE:
        return ty_tuple(tc, apply_kids(tc, t->kids, t->n, s), t->n);
    case TY_FN:
        return ty_fn(tc, apply_kids(tc, t->kids, t->n, s), t->n,
                     ty_apply(tc, t->elem, s), t->aux);
    case TY_ADT:
        return ty_adt(tc, t->decl, apply_kids(tc, t->kids, t->n, s), t->n,
                      apply_rgs(tc, t->rgs, t->nrg, s), t->nrg,
                      apply_cts(tc, t->cargs, t->nct, s), t->nct);
    case TY_DYN:
        return ty_dyn(tc, (DynKind)(t->aux & 3), t->decl, apply_kids(tc, t->kids, t->n, s),
                      t->n, apply_rg(s, t->rg), (uint8_t)(t->aux >> 2));
    }
    return t;
}

bool ty_has_param(const Type *t) {
    return t && (t->flags & TF_HAS_PARAM);
}

bool ty_has_owner(const Type *t, Decl owner) {
    uint32_t i;

    if (!t || !(t->flags & TF_HAS_PARAM))
        return false;
    if (t->kind == TY_PARAM)
        return t->decl == owner;
    if (t->elem && ty_has_owner(t->elem, owner))
        return true;
    for (i = 0; t->kids && i < t->n; i++)
        if (t->kids[i] && ty_has_owner(t->kids[i], owner))
            return true;
    return false;
}
