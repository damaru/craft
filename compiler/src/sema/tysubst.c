#include "sema/types.h"

/* Simultaneous substitution: TY_PARAM, RG_NAMED and CONST_PARAM are replaced
   by position; a replacement is never walked again. RG_STATIC, RG_ELIDED and
   RG_INFER are identity, and a CONST_NEUTRAL term carries only the hash of its
   normal form, so it cannot be rewritten here (the generics stage's normaliser owns that). */

static const Region *subst_rg(const TySubst *s, const Region *r) {
    if (!r || r->k != RG_NAMED || !s->rgs || r->idx >= s->nrgs)
        return r;
    return s->rgs[r->idx] ? s->rgs[r->idx] : r;
}

static const ConstTerm *subst_ct(TyCtx *tc, const TySubst *s, const ConstTerm *c) {
    if (!c)
        return c;
    if (s && s->consts && s->nconsts)
        c = cterm_subst_idx(tc, c, s->consts, s->nconsts);
    return c;
}

static const Type *subst_ty(TyCtx *tc, const Type *t, const TySubst *s);

static const Type **subst_kids(TyCtx *tc, const Type *const *kids, uint32_t n,
                               const TySubst *s) {
    const Type **p;
    uint32_t i;

    if (!kids || !n)
        return NULL;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = subst_ty(tc, kids[i], s);
    return p;
}

static const Region **subst_rgs(TyCtx *tc, const Region *const *rgs, uint32_t n,
                                const TySubst *s) {
    const Region **p;
    uint32_t i;

    if (!rgs || !n)
        return NULL;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = subst_rg(s, rgs[i]);
    return p;
}

static const ConstTerm **subst_cts(TyCtx *tc, const ConstTerm *const *cts, uint32_t n,
                                   const TySubst *s) {
    const ConstTerm **p;
    uint32_t i;

    if (!cts || !n)
        return NULL;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = subst_ct(tc, s, cts[i]);
    return p;
}

static const Type *subst_ty(TyCtx *tc, const Type *t, const TySubst *s) {
    if (!t)
        return NULL;

    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_VAR:
    case TY_COUNT:
        return t;

    case TY_PARAM:
        if (s->types && t->idx < s->ntypes && s->types[t->idx])
            return s->types[t->idx];
        return t;

    case TY_STR:
        return ty_str(tc, subst_rg(s, t->rg));

    case TY_PTR:
        return ty_ptr(tc, subst_ty(tc, t->elem, s));

    case TY_CONST:
        return ty_const(tc, subst_ty(tc, t->elem, s));

    case TY_OWN:
        return ty_own(tc, subst_ty(tc, t->elem, s));

    case TY_GC:
        return ty_gc(tc, subst_ty(tc, t->elem, s));

    case TY_REF:
        return ty_ref(tc, subst_rg(s, t->rg), subst_ty(tc, t->elem, s));

    case TY_MUT:
        return ty_mut(tc, subst_rg(s, t->rg), subst_ty(tc, t->elem, s));

    case TY_SLICE:
        return ty_slice(tc, subst_rg(s, t->rg), subst_ty(tc, t->elem, s), false);

    case TY_SLICE_MUT:
        return ty_slice(tc, subst_rg(s, t->rg), subst_ty(tc, t->elem, s), true);

    case TY_ARRAY:
        return ty_array(tc, subst_ty(tc, t->elem, s), subst_ct(tc, s, t->len));

    case TY_TUPLE:
        return ty_tuple(tc, subst_kids(tc, t->kids, t->n, s), t->n);

    case TY_FN:
        return ty_fn(tc, subst_kids(tc, t->kids, t->n, s), t->n,
                     subst_ty(tc, t->elem, s), t->aux);

    case TY_ADT:
        return ty_adt(tc, t->decl,
                      subst_kids(tc, t->kids, t->n, s), t->n,
                      subst_rgs(tc, t->rgs, t->nrg, s), t->nrg,
                      subst_cts(tc, t->cargs, t->nct, s), t->nct);

    case TY_DYN:
        return ty_dyn(tc, (DynKind)(t->aux & 3u), t->decl,
                      subst_kids(tc, t->kids, t->n, s), t->n,
                      subst_rg(s, t->rg), (uint8_t)(t->aux >> 2));

    case TY_VEC:
        return ty_vec(tc, subst_ty(tc, t->elem, s), subst_ct(tc, s, t->len));

    case TY_MASK:
        return ty_mask(tc, subst_ct(tc, s, t->len));
    }
    return t;
}

const Type *ty_subst(TyCtx *tc, const Type *t, const TySubst *s) {
    return subst_ty(tc, t, s);
}
