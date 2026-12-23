#include "sema/tyops.h"

/* generics A08: one-way matching for dispatch (rules.md H.4 step 2). The pattern
   is an implementation's argument tuple: the parameters of `owner` are its
   variables and bind once; every other parameter is rigid and equals only
   itself. A rebound variable must have the same type again after `shape`.
   Lifetimes are ignored.

   A TY_VAR on the right is an inference variable typeck has not solved yet: it
   matches anything and binds nothing, so dispatch can still find the
   determining candidate that would improve it (Requirement 22). Dispatch
   answers RES_STUCK rather than committing to such a match. */

static bool match_rec(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out,
                      int depth);

static bool match_kids(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out,
                       int depth) {
    uint32_t i;

    if (pat->n != ty->n)
        return false;
    for (i = 0; i < pat->n; i++)
        if (!match_rec(tc, pat->kids[i], ty->kids[i], owner, out, depth + 1))
            return false;
    return true;
}

static bool match_term(const ConstTerm *pat, const ConstTerm *ty, Decl owner, Subst *out) {
    const TyArg *bound;
    TyArg v;

    if (pat == ty)
        return true;
    if (!pat || !ty)
        return false;
    if (pat->k == CONST_PARAM && (Decl)pat->decl == owner) {
        bound = subst_get(out, owner, pat->idx);
        if (bound)
            return bound->k == TA_TERM && bound->term == ty;
        v.k = TA_TERM;
        v.ty = NULL;
        v.rg = NULL;
        v.term = ty;
        subst_bind(out, owner, pat->idx, v);
        return true;
    }
    if (pat->k != ty->k)
        return false;
    switch (pat->k) {
    case CONST_VAL:
        return pat->val == ty->val;
    case CONST_NEUTRAL:
        /* Interned: equality is pointer equality, and a neutral pattern term
           matches only itself. Overlap, which does treat two neutrals as
           unifying, is coherence's rule (H.2), not dispatch's. */
        return pat == ty;
    case CONST_PARAM:
        break;
    case CONST_VAR:
        return pat == ty;
    }
    return pat->decl == ty->decl && pat->idx == ty->idx;
}

static bool match_rec(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out,
                      int depth) {
    const TyArg *bound;
    TyArg v;

    if (pat == ty)
        return true;
    if (!pat || !ty || depth > 64)
        return false;
    if (ty->kind == TY_VAR)
        return true;                       /* not solved yet: matches, binds nothing */
    if (pat->kind == TY_PARAM) {
        if (pat->decl != owner)
            return false;                  /* rigid: only to itself, caught above */
        bound = subst_get(out, owner, pat->idx);
        if (bound) {
            if (bound->k != TA_TYPE || !bound->ty)
                return false;
            return bound->ty->shape == ty->shape;
        }
        v.k = TA_TYPE;
        v.ty = ty;
        v.rg = NULL;
        v.term = NULL;
        subst_bind(out, owner, pat->idx, v);
        return true;
    }
    if (pat->shape == ty->shape)
        return true;
    if (pat->kind != ty->kind)
        return false;

    switch (pat->kind) {
    case TY_ERR:
    case TY_VAR:
        return false;
    case TY_PRIM:
        return pat->prim == ty->prim;
    case TY_STR:
        return true;                       /* regions ignored */
    case TY_PTR:
    case TY_CONST:
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
        return match_rec(tc, pat->elem, ty->elem, owner, out, depth + 1);
    case TY_ARRAY:
        return match_term(pat->len, ty->len, owner, out)
            && match_rec(tc, pat->elem, ty->elem, owner, out, depth + 1);
    case TY_VEC:
        return match_term(pat->len, ty->len, owner, out)
            && match_rec(tc, pat->elem, ty->elem, owner, out, depth + 1);
    case TY_MASK:
        return match_term(pat->len, ty->len, owner, out);
    case TY_TUPLE:
        return match_kids(tc, pat, ty, owner, out, depth);
    case TY_FN:
        return pat->aux == ty->aux && match_kids(tc, pat, ty, owner, out, depth)
            && match_rec(tc, pat->elem, ty->elem, owner, out, depth + 1);
    case TY_ADT: {
        uint32_t i;

        if (pat->decl != ty->decl || pat->nrg != ty->nrg || pat->nct != ty->nct)
            return false;
        for (i = 0; i < pat->nct; i++)
            if (!match_term(pat->cargs[i], ty->cargs[i], owner, out))
                return false;
        return match_kids(tc, pat, ty, owner, out, depth);
    }
    case TY_DYN:
        return pat->aux == ty->aux && pat->decl == ty->decl
            && match_kids(tc, pat, ty, owner, out, depth);
    case TY_PARAM:
        break;
    case TY_COUNT:
        break;
    }
    return false;
}

bool ty_match(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out) {
    return match_rec(tc, pat, ty, owner, out, 0);
}
