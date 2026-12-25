#include <string.h>

#include "sema/reqs.h"

#include "hash.h"
#include "map.h"

/* generics A10: the implementation table.

   Implementation buckets by the head of the first argument after stripping the
   transparent wrappers of Q138, so a lookup of `Iterator`
   over `mut(a, VecIter(a, T))` goes straight to the `VecIter` bucket and then
   always also scans the WILD bucket, where the headless forwarding
   implementation `Iterator(mut(a, I), T) where Iterator(I, T)` sits.

   The bucket is a *lookup* device, not the orphan head: `bucket` strips all
   wrappers down to the first declared type, while `orphan_head` (orphan.c)
   strips the same wrappers but reports no head for a builtin. A primitive or
   `str` bucket is a builtin tag; a parameter, tuple, `ptr`, function or
   `dyn_*` first argument is WILD. */

typedef enum BucketKind { BK_DECL, BK_BUILTIN, BK_WILD } BucketKind;

typedef struct BucketKey {
    ReqId req;
    uint8_t bkind;
    uint8_t tkind;                   /* TyKind for BK_BUILTIN, else 0 */
    uint8_t prim;                    /* PrimKind for BK_BUILTIN/TY_PRIM */
    const void *decl;                /* BK_DECL */
} BucketKey;

typedef struct SatVec { SatId *v; uint32_t n, cap; } SatVec;

struct SatTable {
    GenCtx *g;
    const Sat **sats; uint32_t n, cap;   /* by id - 1, insertion order */
    Map *buckets;                        /* BucketKey* -> SatVec* */
    SatVec *by_req; uint32_t nreq_cap;   /* indexed by ReqId -> SatVec */
};

static uint64_t bucket_hash(const void *p) {
    const BucketKey *k = p;
    uint64_t h = hash_u64(k->req);

    h = hash_combine(h, hash_u64((uint64_t)k->bkind << 16 | (uint64_t)k->tkind << 8 | k->prim));
    return hash_combine(h, hash_u64((uint64_t)(uintptr_t)k->decl));
}

static bool bucket_eq(const void *a, const void *b) {
    const BucketKey *x = a, *y = b;

    return x->req == y->req && x->bkind == y->bkind && x->tkind == y->tkind
        && x->prim == y->prim && x->decl == y->decl;
}

static void sattab_ensure(GenCtx *g) {
    SatTable *t = g->sats;

    if (t)
        return;
    t = arena_alloc(g->ar, sizeof *t);
    t->g = g;
    t->buckets = map_new(bucket_hash, bucket_eq);
    g->sats = t;
}

static void bucket_init(BucketKey *k, ReqId r, const Type *first) {
    k->req = r;
    k->bkind = BK_WILD;
    k->tkind = 0;
    k->prim = 0;
    k->decl = NULL;
    if (!first) {
        k->bkind = BK_BUILTIN;
        k->tkind = (uint8_t)TY_ERR;
        return;
    }

    while (first) {
        switch (first->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
        case TY_SLICE:
        case TY_SLICE_MUT:
        case TY_ARRAY:
            first = first->elem;
            continue;
        default:
            break;
        }
        break;
    }
    if (!first)
        return;
    switch (first->kind) {
    case TY_ADT:
        k->bkind = BK_DECL;
        k->decl = first->decl;
        return;
    case TY_PRIM:
        k->bkind = BK_BUILTIN;
        k->tkind = (uint8_t)TY_PRIM;
        k->prim = first->prim;
        return;
    case TY_STR:
    case TY_PTR:
    case TY_VEC:
    case TY_MASK:
        k->bkind = BK_BUILTIN;
        k->tkind = first->kind;
        return;
    default:
        /* TY_PARAM, TY_TUPLE, TY_FN, TY_DYN, TY_CONST, TY_VAR: no head. */
        return;
    }
}

static SatVec *bucket_vec(GenCtx *g, const BucketKey *k, bool create) {
    SatVec *v = map_get(g->sats->buckets, k);

    if (v || !create)
        return v;
    {
        BucketKey *stored = arena_alloc(g->ar, sizeof *stored);

        *stored = *k;
        v = arena_alloc(g->ar, sizeof *v);
        map_put(g->sats->buckets, stored, v);
    }
    return v;
}

static void satvec_push(GenCtx *g, SatVec *v, SatId id) {
    if (v->n == v->cap) {
        uint32_t cap = v->cap ? v->cap * 2u : 4u;
        SatId *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (v->n)
            memcpy(nv, v->v, (size_t)v->n * sizeof *nv);
        v->v = nv;
        v->cap = cap;
    }
    v->v[v->n++] = id;
}

SatId sattab_add(GenCtx *g, const Sat *s) {
    Sat *copy;
    SatVec *bucket;

    sattab_ensure(g);
    copy = arena_alloc(g->ar, sizeof *copy);
    *copy = *s;
    copy->id = g->sats->n + 1;
    if (g->sats->n == g->sats->cap) {
        uint32_t cap = g->sats->cap ? g->sats->cap * 2u : 8u;
        const Sat **nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (g->sats->n)
            memcpy(nv, g->sats->sats, (size_t)g->sats->n * sizeof *nv);
        g->sats->sats = nv;
        g->sats->cap = cap;
    }
    g->sats->sats[g->sats->n++] = copy;

    {
        BucketKey key;

        bucket_init(&key, copy->req, copy->nargs ? copy->args[0] : NULL);
        bucket = bucket_vec(g, &key, true);
        satvec_push(g, bucket, copy->id);
    }
    if (copy->req >= g->sats->nreq_cap) {
        uint32_t ncap = g->sats->nreq_cap ? g->sats->nreq_cap * 2u : 32u;
        SatVec *nv;

        while (ncap <= copy->req)
            ncap *= 2u;
        nv = arena_alloc(g->ar, (size_t)ncap * sizeof *nv);
        if (g->sats->nreq_cap)
            memcpy(nv, g->sats->by_req, (size_t)g->sats->nreq_cap * sizeof *nv);
        g->sats->by_req = nv;
        g->sats->nreq_cap = ncap;
    }
    satvec_push(g, &g->sats->by_req[copy->req], copy->id);
    return copy->id;
}

uint32_t sattab_count(const GenCtx *g) {
    return g->sats ? g->sats->n : 0;
}

const Sat *sat_get(const GenCtx *g, SatId id) {
    if (!g->sats || id == 0 || id > g->sats->n)
        return NULL;
    return g->sats->sats[id - 1];
}

SatList sattab_candidates(const GenCtx *g, ReqId r, const Type *first_arg) {
    SatList out;
    GenCtx *gg = (GenCtx *)g;
    SatVec *a, *w = NULL;
    BucketKey key;
    uint32_t i;

    out.ids = NULL;
    out.n = 0;
    if (!g->sats)
        return out;
    bucket_init(&key, r, first_arg);
    a = bucket_vec(gg, &key, false);
    if (key.bkind != BK_WILD) {
        BucketKey wk;

        memset(&wk, 0, sizeof wk);
        wk.req = r;
        wk.bkind = BK_WILD;
        w = bucket_vec(gg, &wk, false);
    }
    if (!a && !w)
        return out;
    if (a && !w) {
        out.ids = a->v;
        out.n = a->n;
        return out;
    }
    if (w && !a) {
        out.ids = w->v;
        out.n = w->n;
        return out;
    }
    {
        uint32_t total = a->n + w->n;
        SatId *ids = arena_alloc(g->ar, (size_t)(total ? total : 1) * sizeof *ids);
        uint32_t n = 0;

        for (i = 0; i < a->n; i++)
            ids[n++] = a->v[i];
        for (i = 0; i < w->n; i++)
            ids[n++] = w->v[i];
        out.ids = ids;
        out.n = n;
    }
    return out;
}

void sattab_free(SatTable *t) {
    if (!t)
        return;
    map_free(t->buckets);
    t->buckets = NULL;
}

SatList sattab_of_req(const GenCtx *g, ReqId r) {
    SatList out;

    out.ids = NULL;
    out.n = 0;
    if (!g->sats || r >= g->sats->nreq_cap)
        return out;
    out.ids = g->sats->by_req[r].v;
    out.n = g->sats->by_req[r].n;
    return out;
}
