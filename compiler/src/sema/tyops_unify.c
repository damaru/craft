#include <string.h>

#include "sema/tyops.h"

/* M4a A07: unification of two argument tuples, ignoring lifetimes (Key
   decision 1).  The variables are the parameters of the two owners `oa` and
   `ob`; every other parameter is rigid.  Union-find over (decl, index) entries
   handles a parameter of one tuple that meets a parameter of the other
   (`Vec(T)` against `Vec(U)` binds T and U together); an occurs check refuses
   `T` against `Vec(T)`.

   Const terms: a parameter binds like a type parameter; CONST_VAL matches by
   value; two different CONST_NEUTRAL terms are *assumed* to unify and set
   neutral_seen, so a possible overlap is reported rather than assumed away
   (rules.md H.2, G.5.2).  A CONST_NEUTRAL term and a closed term of another
   kind are *not* equal - the strict unif_args keeps answering false - but they
   may be equal for some normal form of the neutral term, so `soft` mode
   assumes them equal for the question "could these overlap" (H.2, G.5.3).
   Regions are never compared. */

typedef enum UEntKind { UE_TYPE, UE_TERM } UEntKind;

typedef struct UEnt {
    Decl owner; uint32_t idx;
    UEntKind kind;
    uint32_t parent;                 /* union-find, root points at itself */
    bool bound;
    TyArg val;
} UEnt;

struct Unifier {
    Arena *ar;
    UEnt *e; uint32_t n, cap;
    Decl oa, ob;
    bool neutral_seen;
    bool soft;                       /* assume a neutral term may equal any term */
};

Unifier *unif_new(Arena *ar) {
    Unifier *u = arena_alloc(ar, sizeof *u);

    u->ar = ar;
    return u;
}

static uint32_t uf_find(Unifier *u, uint32_t i) {
    while (u->e[i].parent != i) {
        u->e[i].parent = u->e[u->e[i].parent].parent;
        i = u->e[i].parent;
    }
    return i;
}

static uint32_t uf_root(Unifier *u, Decl owner, uint32_t idx, UEntKind kind) {
    uint32_t i;

    for (i = 0; i < u->n; i++)
        if (u->e[i].owner == owner && u->e[i].idx == idx && u->e[i].kind == kind)
            return uf_find(u, i);
    if (u->n == u->cap) {
        uint32_t cap = u->cap ? u->cap * 2u : 8u;
        UEnt *e = arena_alloc(u->ar, (size_t)cap * sizeof *e);

        if (u->n)
            memcpy(e, u->e, (size_t)u->n * sizeof *e);
        u->e = e;
        u->cap = cap;
    }
    u->e[u->n].owner = owner;
    u->e[u->n].idx = idx;
    u->e[u->n].kind = kind;
    u->e[u->n].parent = u->n;
    u->e[u->n].bound = false;
    u->n++;
    return u->n - 1;
}

static bool is_owner(const Unifier *u, Decl d) {
    return d != NULL && (d == u->oa || d == u->ob);
}

static bool is_type_var(const Unifier *u, const Type *t) {
    return t && t->kind == TY_PARAM && is_owner(u, t->decl);
}

static bool is_term_var(const Unifier *u, const ConstTerm *c) {
    return c && c->k == CONST_PARAM && is_owner(u, (Decl)c->decl);
}

/* Does the variable (owner, idx) occur in t, following bound variables? */
static bool occurs_type(Unifier *u, Decl owner, uint32_t idx, const Type *t, int depth) {
    uint32_t i;
    uint32_t r;

    if (!t || depth > 64)
        return false;
    if (t->kind == TY_PARAM) {
        if (t->decl == owner && t->idx == idx)
            return true;
        if (!is_type_var(u, t))
            return false;
        r = uf_root(u, t->decl, t->idx, UE_TYPE);
        return u->e[r].bound && occurs_type(u, owner, idx, u->e[r].val.ty, depth + 1);
    }
    if (t->elem && occurs_type(u, owner, idx, t->elem, depth + 1))
        return true;
    for (i = 0; t->kids && i < t->n; i++)
        if (t->kids[i] && occurs_type(u, owner, idx, t->kids[i], depth + 1))
            return true;
    return false;
}

static bool occurs_term(Unifier *u, Decl owner, uint32_t idx, const ConstTerm *c, int depth) {
    uint32_t r;

    if (!c || depth > 64 || c->k != CONST_PARAM || !is_term_var(u, c))
        return false;
    if ((Decl)c->decl == owner && c->idx == idx)
        return true;
    r = uf_root(u, (Decl)c->decl, c->idx, UE_TERM);
    return u->e[r].bound && occurs_term(u, owner, idx, u->e[r].val.term, depth + 1);
}

static bool bind_type_var(Unifier *u, const Type *v, const Type *t) {
    uint32_t r = uf_root(u, (Decl)v->decl, v->idx, UE_TYPE);

    if (u->e[r].bound)
        return true;                       /* unify() compares the binding instead */
    if (occurs_type(u, (Decl)v->decl, v->idx, t, 0))
        return false;
    u->e[r].bound = true;
    u->e[r].val.k = TA_TYPE;
    u->e[r].val.ty = t;
    return true;
}

static bool bind_term_var(Unifier *u, const ConstTerm *v, const ConstTerm *t) {
    uint32_t r = uf_root(u, (Decl)v->decl, v->idx, UE_TERM);

    if (u->e[r].bound)
        return true;
    if (occurs_term(u, (Decl)v->decl, v->idx, t, 0))
        return false;
    u->e[r].bound = true;
    u->e[r].val.k = TA_TERM;
    u->e[r].val.term = t;
    return true;
}

/* The current value of a variable, or NULL when it is still free.  A chain of
   variables ends either at a free variable (NULL) or at a binding. */
static const Type *type_var_value(Unifier *u, const Type *v, int depth) {
    uint32_t r;

    if (!v || v->kind != TY_PARAM || !is_owner(u, v->decl) || depth > 64)
        return NULL;
    r = uf_root(u, v->decl, v->idx, UE_TYPE);
    if (!u->e[r].bound)
        return NULL;
    if (u->e[r].val.ty && u->e[r].val.ty->kind == TY_PARAM && is_type_var(u, u->e[r].val.ty)) {
        const Type *inner = type_var_value(u, u->e[r].val.ty, depth + 1);

        return inner ? inner : u->e[r].val.ty;
    }
    return u->e[r].val.ty;
}

static const ConstTerm *term_var_value(Unifier *u, const ConstTerm *c) {
    uint32_t r;

    if (!is_term_var(u, c))
        return NULL;
    r = uf_root(u, (Decl)c->decl, c->idx, UE_TERM);
    return u->e[r].bound ? u->e[r].val.term : NULL;
}

static bool unify_type(Unifier *u, const Type *a, const Type *b);

static bool unify_kids(Unifier *u, const Type *a, const Type *b) {
    uint32_t i;

    if (a->n != b->n)
        return false;
    for (i = 0; i < a->n; i++)
        if (!unify_type(u, a->kids[i], b->kids[i]))
            return false;
    return true;
}

static bool unify_term(Unifier *u, const ConstTerm *a, const ConstTerm *b) {
    const ConstTerm *va, *vb;

    if (a == b)
        return true;
    if (!a || !b)
        return false;
    if (is_term_var(u, a)) {
        va = term_var_value(u, a);
        if (va)
            return unify_term(u, va, b);
        return bind_term_var(u, a, b);
    }
    if (is_term_var(u, b)) {
        vb = term_var_value(u, b);
        if (vb)
            return unify_term(u, a, vb);
        return bind_term_var(u, b, a);
    }
    if (u->soft && (a->k == CONST_NEUTRAL || b->k == CONST_NEUTRAL)) {
        /* "Could be equal": a neutral term has no known normal form, so it may
           equal a closed one.  The conservative answer is a possible overlap
           (rules.md H.2, G.5.3); the strict answer stays "not equal". */
        u->neutral_seen = true;
        return true;
    }
    if (a->k != b->k)
        return false;
    switch (a->k) {
    case CONST_VAL:
        return a->val == b->val;
    case CONST_NEUTRAL:
        /* rules.md G.5.2: two neutral terms that are not identical are
           treated as unifying, so the overlap is reported. */
        u->neutral_seen = true;
        return true;
    case CONST_PARAM:
        break;
    case CONST_VAR:
        return a == b;
    }
    return a->decl == b->decl && a->idx == b->idx;
}

static bool unify_consts(Unifier *u, const ConstTerm *const *a, uint32_t na,
                         const ConstTerm *const *b, uint32_t nb) {
    uint32_t i;

    if (na != nb)
        return false;
    for (i = 0; i < na; i++)
        if (!unify_term(u, a[i], b[i]))
            return false;
    return true;
}

static bool unify_type(Unifier *u, const Type *a, const Type *b) {
    const Type *va, *vb;

    if (a == b)
        return true;
    if (!a || !b)
        return false;
    /* TY_ERR absorbs: a type that already failed keeps the table quiet. */
    if (a->kind == TY_ERR || b->kind == TY_ERR)
        return true;

    if (is_type_var(u, a)) {
        va = type_var_value(u, a, 0);
        if (va)
            return unify_type(u, va, b);
    }
    if (is_type_var(u, b)) {
        vb = type_var_value(u, b, 0);
        if (vb)
            return unify_type(u, a, vb);
    }
    if (is_type_var(u, a))
        return bind_type_var(u, a, b);
    if (is_type_var(u, b))
        return bind_type_var(u, b, a);

    /* Equal ignoring lifetimes is exactly shape equality (Key decision 1). */
    if (a->shape == b->shape)
        return true;
    if (a->kind != b->kind)
        return false;

    switch (a->kind) {
    case TY_ERR:
    case TY_VAR:
        return false;
    case TY_PRIM:
        return a->prim == b->prim;
    case TY_STR:
        return true;                       /* regions ignored */
    case TY_PTR:
        /* ptr(T) is invariant in T (generics.md §2), but invariance is the
           borrow checker's; equality of the pointee is this walk's. */
        return unify_type(u, a->elem, b->elem);
    case TY_CONST:
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
        return unify_type(u, a->elem, b->elem);
    case TY_ARRAY:
        return unify_term(u, a->len, b->len) && unify_type(u, a->elem, b->elem);
    case TY_VEC:
        return unify_term(u, a->len, b->len) && unify_type(u, a->elem, b->elem);
    case TY_MASK:
        return unify_term(u, a->len, b->len);
    case TY_TUPLE:
        return unify_kids(u, a, b);
    case TY_FN:
        return a->aux == b->aux && unify_kids(u, a, b) && unify_type(u, a->elem, b->elem);
    case TY_ADT:
        return a->decl == b->decl && a->nrg == b->nrg
            && unify_kids(u, a, b) && unify_consts(u, a->cargs, a->nct, b->cargs, b->nct);
    case TY_DYN:
        /* DynKind and the Send/Sync bits are part of the type. */
        return a->aux == b->aux && a->decl == b->decl && unify_kids(u, a, b);
    case TY_PARAM:
        /* Both rigid (the variables were handled above). */
        return a->decl == b->decl && a->idx == b->idx;
    case TY_COUNT:
        break;
    }
    return false;
}

static bool unif_run(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a,
                     const Type *const *b, uint32_t n, bool soft) {
    uint32_t i;

    (void)tc;
    u->n = 0;
    u->neutral_seen = false;
    u->oa = oa;
    u->ob = ob;
    u->soft = soft;
    for (i = 0; i < n; i++)
        if (!unify_type(u, a[i], b[i]))
            return false;
    return true;
}

bool unif_args(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a,
               const Type *const *b, uint32_t n) {
    return unif_run(u, tc, oa, ob, a, b, n, false);
}

bool unif_args_possible(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a,
                        const Type *const *b, uint32_t n) {
    return unif_run(u, tc, oa, ob, a, b, n, true);
}

bool unif_neutral_seen(const Unifier *u) {
    return u->neutral_seen;
}

bool unif_empty(const Unifier *u) {
    return u->n == 0;
}

static const Type *apply_rec(Unifier *u, TyCtx *tc, const Type *t, int depth);

static const Type *const *apply_kids(Unifier *u, TyCtx *tc, const Type *const *kids, uint32_t n,
                               int depth) {
    const Type **p;
    uint32_t i;

    if (!kids || !n)
        return kids;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = apply_rec(u, tc, kids[i], depth + 1);
    return p;
}

static const ConstTerm *apply_term(Unifier *u, const ConstTerm *c) {
    const ConstTerm *v;

    if (!c || c->k != CONST_PARAM)
        return c;
    v = term_var_value(u, c);
    return v ? v : c;
}

static const ConstTerm *const *apply_terms(Unifier *u, TyCtx *tc, const ConstTerm *const *cs,
                                     uint32_t n) {
    const ConstTerm **p;
    uint32_t i;

    if (!cs || !n)
        return cs;
    p = arena_alloc(tyctx_arena(tc), (size_t)n * sizeof *p);
    for (i = 0; i < n; i++)
        p[i] = apply_term(u, cs[i]);
    return p;
}

static const Type *apply_rec(Unifier *u, TyCtx *tc, const Type *t, int depth) {
    const Type *v;

    if (!t || depth > 64)
        return t;
    if (t->kind == TY_PARAM) {
        v = type_var_value(u, t, 0);
        return v ? v : t;
    }
    switch (t->kind) {
    case TY_ERR:
    case TY_PRIM:
    case TY_STR:
    case TY_VAR:
    case TY_COUNT:
        return t;
    case TY_PTR:
        return ty_ptr(tc, apply_rec(u, tc, t->elem, depth + 1));
    case TY_CONST:
        return ty_const(tc, apply_rec(u, tc, t->elem, depth + 1));
    case TY_OWN:
        return ty_own(tc, apply_rec(u, tc, t->elem, depth + 1));
    case TY_GC:
        return ty_gc(tc, apply_rec(u, tc, t->elem, depth + 1));
    case TY_REF:
        return ty_ref(tc, t->rg, apply_rec(u, tc, t->elem, depth + 1));
    case TY_MUT:
        return ty_mut(tc, t->rg, apply_rec(u, tc, t->elem, depth + 1));
    case TY_SLICE:
        return ty_slice(tc, t->rg, apply_rec(u, tc, t->elem, depth + 1), false);
    case TY_SLICE_MUT:
        return ty_slice(tc, t->rg, apply_rec(u, tc, t->elem, depth + 1), true);
    case TY_ARRAY:
        return ty_array(tc, apply_rec(u, tc, t->elem, depth + 1), apply_term(u, t->len));
    case TY_VEC:
        return ty_vec(tc, apply_rec(u, tc, t->elem, depth + 1), apply_term(u, t->len));
    case TY_MASK:
        return ty_mask(tc, apply_term(u, t->len));
    case TY_TUPLE:
        return ty_tuple(tc, apply_kids(u, tc, t->kids, t->n, depth), t->n);
    case TY_FN:
        return ty_fn(tc, apply_kids(u, tc, t->kids, t->n, depth), t->n,
                     apply_rec(u, tc, t->elem, depth + 1), t->aux);
    case TY_ADT:
        return ty_adt(tc, t->decl, apply_kids(u, tc, t->kids, t->n, depth), t->n, t->rgs,
                      t->nrg, apply_terms(u, tc, t->cargs, t->nct), t->nct);
    case TY_DYN:
        return ty_dyn(tc, (DynKind)(t->aux & 3), t->decl,
                      apply_kids(u, tc, t->kids, t->n, depth), t->n, t->rg,
                      (uint8_t)(t->aux >> 2));
    case TY_PARAM:
        break;
    }
    return t;
}

const Type *unif_apply(Unifier *u, TyCtx *tc, const Type *t) {
    return apply_rec(u, tc, t, 0);
}

bool unif_bindings(Unifier *u, TyCtx *tc, Decl owner, Subst *out) {
    uint32_t i;

    for (i = 0; i < u->n; i++) {
        uint32_t r = uf_find(u, i);
        TyArg v;

        if (!u->e[r].bound || u->e[r].owner != owner)
            continue;
        v = u->e[r].val;
        if (v.k == TA_TYPE)
            v.ty = unif_apply(u, tc, v.ty);
        else if (v.k == TA_TERM)
            v.term = apply_term(u, v.term);
        subst_bind(out, owner, u->e[r].idx, v);
    }
    return true;
}
