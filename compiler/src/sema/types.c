#include "sema/types.h"

#include <stdlib.h>
#include <string.h>

#include "hash.h"
#include "map.h"
#include "sema/tyintern.h"

struct TyCtx {
    Arena *arena;
    Interner *names;
    TyIntern *ti;
    const TyHost *host;
    ParamOracle oracle;
    void *oracle_self;
};

/* ---- structural keys: flags, shape and id are derived, never part of identity ---- */

static uint64_t ty_hash(const void *key) {
    const Type *t = key;
    uint64_t h = hash_u64((uint64_t)t->kind
                          | ((uint64_t)t->prim << 8)
                          | ((uint64_t)t->aux << 16));

    h = hash_combine(h, hash_u64(t->nrg));
    h = hash_combine(h, hash_u64(t->nct));
    h = hash_combine(h, hash_u64(t->n));
    h = hash_combine(h, hash_u64(t->idx));
    h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->elem));
    h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->rg));
    h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->len));
    h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->decl));
    for (uint32_t i = 0; t->kids && i < t->n; i++)
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->kids[i]));
    for (uint32_t i = 0; t->rgs && i < t->nrg; i++)
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->rgs[i]));
    for (uint32_t i = 0; t->cargs && i < t->nct; i++)
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->cargs[i]));
    return h;
}

static bool ty_eq(const void *a, const void *b) {
    const Type *x = a, *y = b;

    if (x == y)
        return true;
    if (x->kind != y->kind || x->prim != y->prim || x->aux != y->aux)
        return false;
    if (x->nrg != y->nrg || x->nct != y->nct || x->n != y->n || x->idx != y->idx)
        return false;
    if (x->elem != y->elem || x->rg != y->rg || x->len != y->len || x->decl != y->decl)
        return false;
    for (uint32_t i = 0; i < x->n; i++)
        if (x->kids[i] != y->kids[i])
            return false;
    for (uint32_t i = 0; i < x->nrg; i++)
        if (x->rgs[i] != y->rgs[i])
            return false;
    for (uint32_t i = 0; i < x->nct; i++)
        if (x->cargs[i] != y->cargs[i])
            return false;
    return true;
}

static uint64_t region_hash(const void *key) {
    const Region *r = key;
    uint64_t h = hash_u64((uint64_t)r->k);
    h = hash_combine(h, hash_u64(r->name));
    h = hash_combine(h, hash_u64(r->idx));
    return h;
}

static bool region_eq(const void *a, const void *b) {
    const Region *x = a, *y = b;
    return x->k == y->k && x->name == y->name && x->idx == y->idx;
}

static uint64_t const_hash(const void *key) {
    const ConstTerm *c = key;
    uint64_t h = hash_u64((uint64_t)c->k);
    h = hash_combine(h, hash_u64(c->val));
    h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)c->decl));
    h = hash_combine(h, hash_u64(c->idx));
    h = hash_combine(h, hash_u64(c->nf_hash));
    return h;
}

static bool const_eq(const void *a, const void *b) {
    const ConstTerm *x = a, *y = b;
    return x->k == y->k && x->val == y->val && x->decl == y->decl
        && x->idx == y->idx && x->nf_hash == y->nf_hash;
}

/* ---- flags and shape ---- */

static uint16_t type_flags(const Type *t) {
    const uint16_t inherited = TF_HAS_VAR | TF_HAS_PARAM | TF_HAS_ERR | TF_HAS_REGION;
    uint16_t f = 0;

    switch (t->kind) {
    case TY_ERR: f |= TF_HAS_ERR; break;
    case TY_PARAM: f |= TF_HAS_PARAM; break;
    case TY_VAR: f |= TF_HAS_VAR; break;
    default: break;
    }
    if (t->rg && t->rg->k != RG_ELIDED)
        f |= TF_HAS_REGION;
    for (uint32_t i = 0; t->rgs && i < t->nrg; i++)
        if (t->rgs[i] && t->rgs[i]->k != RG_ELIDED)
            f |= TF_HAS_REGION;
    if (t->elem)
        f |= (uint16_t)(t->elem->flags & inherited);
    for (uint32_t i = 0; t->kids && i < t->n; i++)
        if (t->kids[i])
            f |= (uint16_t)(t->kids[i]->flags & inherited);
    /* A `const` parameter in an array length or a type argument is a
       parameter of the type too: ty_apply's apply_kids skips a type whose
       flag is clear, so `[n]i32` was never substituted at a call
       (ISS-675 #4, the call instantiated `at(i32, 3, [3]i32)` against
       `[n]i32`). */
    if (t->len && (t->len->k == CONST_PARAM || t->len->k == CONST_NEUTRAL))
        f |= TF_HAS_PARAM;
    if (t->len && t->len->k == CONST_VAR)
        f |= TF_HAS_VAR;
    for (uint32_t i = 0; t->cargs && i < t->nct; i++) {
        if (t->cargs[i] &&
            (t->cargs[i]->k == CONST_PARAM || t->cargs[i]->k == CONST_NEUTRAL))
            f |= TF_HAS_PARAM;
        if (t->cargs[i] && t->cargs[i]->k == CONST_VAR)
            f |= TF_HAS_VAR;
    }
    return f;
}

static const Type *shape_of(TyIntern *ti, const Type *t) {
    Type p;
    const Type **kids;
    const Region **rgs;

    if (!(t->flags & TF_HAS_REGION))
        return t;

    p = *t;
    p.id = 0;
    p.flags = 0;
    p.shape = NULL;
    if (p.rg && p.rg->k != RG_ELIDED)
        p.rg = &ti->elided;
    if (p.elem)
        p.elem = p.elem->shape;
    if (p.kids && p.n) {
        kids = arena_alloc(ti->arena, (size_t)p.n * sizeof *kids);
        for (uint32_t i = 0; i < p.n; i++)
            kids[i] = p.kids[i]->shape;
        p.kids = kids;
    }
    if (p.rgs && p.nrg) {
        rgs = arena_alloc(ti->arena, (size_t)p.nrg * sizeof *rgs);
        for (uint32_t i = 0; i < p.nrg; i++)
            rgs[i] = p.rgs[i] && p.rgs[i]->k != RG_ELIDED ? &ti->elided : p.rgs[i];
        p.rgs = rgs;
    }
    return tyintern_type(ti, &p);
}

/* ---- interning table ---- */

const Type *tyintern_type(TyIntern *ti, const Type *probe) {
    const Type *hit = map_get(ti->types, probe);
    Type *t;

    if (hit)
        return hit;
    t = arena_alloc(ti->arena, sizeof *t);
    *t = *probe;
    t->id = ti->next_type_id++;
    t->flags = type_flags(t);
    t->shape = NULL;
    map_put(ti->types, t, t);
    t->shape = shape_of(ti, t);
    return t;
}

TyIntern *tyintern_new(Arena *a) {
    TyIntern *ti = xcalloc(1, sizeof *ti);

    ti->arena = a;
    ti->types = map_new(ty_hash, ty_eq);
    ti->regions = map_new(region_hash, region_eq);
    ti->consts = map_new(const_hash, const_eq);
    ti->cvars = map_new_ptr();
    ti->elided.k = RG_ELIDED;
    map_put(ti->regions, &ti->elided, &ti->elided);
    return ti;
}

void tyintern_free(TyIntern *ti) {
    if (!ti)
        return;
    map_free(ti->types);
    map_free(ti->regions);
    map_free(ti->consts);
    map_free(ti->cvars);
    free(ti);
}

Arena *tyintern_arena(const TyIntern *ti) { return ti->arena; }

uint32_t tyintern_fresh_id(TyIntern *ti) { return ti->next_type_id++; }

/* ---- TyCtx ---- */

TyCtx *tyctx_new(Arena *a, Interner *names) {
    TyCtx *tc = arena_alloc(a, sizeof *tc);

    tc->arena = a;
    tc->names = names;
    tc->ti = tyintern_new(a);
    return tc;
}

void tyctx_free(TyCtx *tc) {
    if (!tc)
        return;
    tyintern_free(tc->ti);
    tc->ti = NULL;
}

void tyctx_set_host(TyCtx *tc, const TyHost *h) { tc->host = h; }

const TyHost *tyctx_host(const TyCtx *tc) { return tc->host; }

const char *tyctx_sym_str(const TyCtx *tc, Sym s) {
    if (!tc || !tc->names || !s)
        return "";
    return intern_str(tc->names, s, NULL);
}

const char *tyctx_param_name(const TyCtx *tc, const void *decl, uint32_t idx) {
    const TyHost *h;
    char buf[32];
    int n;
    char *out;

    if (!tc)
        return "";
    h = tc->host;
    if (h && h->param_name) {
        Sym s = h->param_name(h->self, decl, idx);
        if (s)
            return tyctx_sym_str(tc, s);
    }
    n = snprintf(buf, sizeof buf, "#%u", idx);
    out = arena_alloc(tc->arena, (size_t)n + 1);
    memcpy(out, buf, (size_t)n + 1);
    return out;
}

void tyctx_set_param_oracle(TyCtx *tc, ParamOracle f, void *self) {
    tc->oracle = f;
    tc->oracle_self = self;
}

ParamOracle tyctx_param_oracle(const TyCtx *tc, void **self) {
    if (self)
        *self = tc->oracle_self;
    return tc->oracle;
}

Arena *tyctx_arena(const TyCtx *tc) { return tc->arena; }

TyIntern *tyctx_intern(TyCtx *tc) { return tc->ti; }

/* ---- constructors ---- */

static const Type *const *dup_types(TyIntern *ti, const Type *const *a, uint32_t n) {
    const Type **p;

    if (!a || !n)
        return NULL;
    p = arena_alloc(ti->arena, (size_t)n * sizeof *p);
    memcpy(p, a, (size_t)n * sizeof *p);
    return p;
}

static const Region *const *dup_regions(TyIntern *ti, const Region *const *a, uint32_t n) {
    const Region **p;

    if (!a || !n)
        return NULL;
    p = arena_alloc(ti->arena, (size_t)n * sizeof *p);
    memcpy(p, a, (size_t)n * sizeof *p);
    return p;
}

static const ConstTerm *const *dup_consts(TyIntern *ti, const ConstTerm *const *a, uint32_t n) {
    const ConstTerm **p;

    if (!a || !n)
        return NULL;
    p = arena_alloc(ti->arena, (size_t)n * sizeof *p);
    memcpy(p, a, (size_t)n * sizeof *p);
    return p;
}

const Type *ty_prim(TyCtx *tc, PrimKind p) {
    Type t = { .kind = TY_PRIM, .prim = (uint8_t)p };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_err(TyCtx *tc) {
    Type t = { .kind = TY_ERR };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_str(TyCtx *tc, const Region *r) {
    Type t = { .kind = TY_STR, .rg = r ? r : &tc->ti->elided };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_ptr(TyCtx *tc, const Type *elem) {
    Type t = { .kind = TY_PTR, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_const(TyCtx *tc, const Type *elem) {
    Type t = { .kind = TY_CONST, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_own(TyCtx *tc, const Type *elem) {
    Type t = { .kind = TY_OWN, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_gc(TyCtx *tc, const Type *elem) {
    Type t = { .kind = TY_GC, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_ref(TyCtx *tc, const Region *r, const Type *elem) {
    Type t = { .kind = TY_REF, .rg = r ? r : &tc->ti->elided, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_mut(TyCtx *tc, const Region *r, const Type *elem) {
    Type t = { .kind = TY_MUT, .rg = r ? r : &tc->ti->elided, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_slice(TyCtx *tc, const Region *r, const Type *elem, bool is_mut) {
    Type t = { .kind = is_mut ? TY_SLICE_MUT : TY_SLICE,
               .rg = r ? r : &tc->ti->elided, .elem = elem };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_array(TyCtx *tc, const Type *elem, const ConstTerm *len) {
    Type t = { .kind = TY_ARRAY, .elem = elem, .len = len };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_tuple(TyCtx *tc, const Type *const *elems, uint32_t n) {
    Type t = { .kind = TY_TUPLE, .n = n, .kids = dup_types(tc->ti, elems, n) };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_fn(TyCtx *tc, const Type *const *params, uint32_t n, const Type *ret,
                  uint8_t fnflags) {
    Type t = { .kind = TY_FN, .aux = fnflags, .n = n,
               .kids = dup_types(tc->ti, params, n), .elem = ret };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_adt(TyCtx *tc, const void *decl, const Type *const *args, uint32_t n,
                   const Region *const *rgs, uint32_t nrg,
                   const ConstTerm *const *cargs, uint32_t nct) {
    Type t = { .kind = TY_ADT, .decl = decl,
               .n = n, .kids = dup_types(tc->ti, args, n),
               .nrg = (uint16_t)nrg, .rgs = dup_regions(tc->ti, rgs, nrg),
               .nct = (uint16_t)nct, .cargs = dup_consts(tc->ti, cargs, nct) };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_param(TyCtx *tc, const void *decl, uint32_t idx) {
    Type t = { .kind = TY_PARAM, .decl = decl, .idx = idx };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_dyn(TyCtx *tc, DynKind k, const void *req, const Type *const *args, uint32_t n,
                   const Region *r, uint8_t bounds) {
    Type t = { .kind = TY_DYN,
               .aux = (uint8_t)((unsigned)k | ((unsigned)bounds << 2)),
               .decl = req, .n = n, .kids = dup_types(tc->ti, args, n),
               .rg = r ? r : &tc->ti->elided };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_vec(TyCtx *tc, const Type *lane, const ConstTerm *n) {
    Type t = { .kind = TY_VEC, .elem = lane, .len = n };
    return tyintern_type(tc->ti, &t);
}

const Type *ty_mask(TyCtx *tc, const ConstTerm *n) {
    Type t = { .kind = TY_MASK, .len = n };
    return tyintern_type(tc->ti, &t);
}

/* ---- shape predicates (traits.c owns the Copy/Zeroable/Drop queries) ---- */

bool ty_is_prim(const Type *t, PrimKind p) {
    return t && t->kind == TY_PRIM && t->prim == (uint8_t)p;
}

bool ty_is_int(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return false;
    return t->prim <= P_USIZE || (t->prim >= P_C_CHAR && t->prim <= P_C_SSIZE);
}

bool ty_is_float(const Type *t) {
    return t && t->kind == TY_PRIM && (t->prim == P_F32 || t->prim == P_F64);
}

bool ty_is_signed(const Type *t) {
    if (!t)
        return false;
    if (t->kind == TY_VAR)
        t = ty_prune(t);
    if (!t || t->kind != TY_PRIM)
        return false;
    return prim_is_signed((PrimKind)t->prim);
}

bool ty_is_numeric(const Type *t) { return ty_is_int(t) || ty_is_float(t); }

bool ty_is_plain_value(const Type *t) {
    if (!t)
        return false;
    switch (t->kind) {
    case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_STR:
    case TY_PTR: case TY_DYN: case TY_FN:
        return false;
    default:
        return true;
    }
}

bool ty_is_closure(const Type *t) {
    if (!t)
        return false;
    if (t->kind != TY_REF && t->kind != TY_MUT && t->kind != TY_OWN && t->kind != TY_GC)
        return false;
    return t->elem && t->elem->kind == TY_FN;
}
