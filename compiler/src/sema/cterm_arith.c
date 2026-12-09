#include "sema/types.h"

#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "hash.h"
#include "map.h"

/* Polynomial normal forms over const parameters.  A monomial is an integer
   coefficient times a multiset of parameters held in sorted order; a
   polynomial is a sorted list of monomials with distinct parameter multisets
   plus a constant term.  Only the hash of a normal form is stored in the
   interned ConstTerm, so the structures below are kept in a per-TyCtx side
   table for later folding of nested expressions. */

typedef struct PKey { const void *decl; uint32_t idx; } PKey;

typedef struct Mono {
    int64_t coef;
    PKey *ps;
    uint32_t np;
} Mono;

typedef struct Poly {
    Mono *m;
    uint32_t nm;
    int64_t c;
} Poly;

#define TAG_VAL   0x51a7e1d3u
#define TAG_PARAM 0x2c93b7f5u
#define TAG_POLY  0x7be4c16du
#define TAG_OP    0x93d5a28fu

/* ---- per-TyCtx registry: nf_hash -> Poly ---- */

#define REG_MAX 8

static struct {
    TyCtx *tc;
    Map *m;
} g_reg[REG_MAX];
static bool g_atexit;

static void reg_dispose(void) {
    for (int i = 0; i < REG_MAX; i++) {
        if (g_reg[i].m)
            map_free(g_reg[i].m);
        g_reg[i].m = NULL;
        g_reg[i].tc = NULL;
    }
}

static uint64_t reg_hash(const void *k) {
    return hash_u64((uint64_t)(uintptr_t)k);
}

static bool reg_eq(const void *a, const void *b) { return a == b; }

static Map *reg_map(TyCtx *tc) {
    int slot = -1;

    for (int i = 0; i < REG_MAX; i++) {
        if (g_reg[i].m && g_reg[i].tc == tc)
            return g_reg[i].m;
        if (!g_reg[i].m && slot < 0)
            slot = i;
    }
    if (!g_atexit) {
        atexit(reg_dispose);
        g_atexit = true;
    }
    if (slot < 0) {
        slot = 0;
        map_free(g_reg[slot].m);
    }
    g_reg[slot].tc = tc;
    g_reg[slot].m = map_new(reg_hash, reg_eq);
    return g_reg[slot].m;
}

static Poly *reg_find(TyCtx *tc, uint64_t h) {
    Map *m = reg_map(tc);
    return map_get(m, MAP_KEY(h));
}

static void reg_put(TyCtx *tc, uint64_t h, const Poly *p) {
    Map *m = reg_map(tc);
    Poly *slot = arena_alloc(tyctx_arena(tc), sizeof *slot);

    *slot = *p;
    map_put(m, MAP_KEY(h), slot);
}

/* ---- small helpers ---- */

static int64_t val_of(uint64_t v) {
    int64_t x;
    memcpy(&x, &v, sizeof x);
    return x;
}

static uint64_t bits_of(int64_t x) {
    uint64_t v;
    memcpy(&v, &x, sizeof v);
    return v;
}

static bool add_i64(int64_t a, int64_t b, int64_t *r) { return !__builtin_add_overflow(a, b, r); }
static bool sub_i64(int64_t a, int64_t b, int64_t *r) { return !__builtin_sub_overflow(a, b, r); }
static bool mul_i64(int64_t a, int64_t b, int64_t *r) { return !__builtin_mul_overflow(a, b, r); }

static bool neg_i64(int64_t a, int64_t *r) {
    if (a == INT64_MIN)
        return false;
    *r = -a;
    return true;
}

static int key_cmp(PKey x, PKey y) {
    uintptr_t a = (uintptr_t)x.decl, b = (uintptr_t)y.decl;

    if (a != b)
        return a < b ? -1 : 1;
    if (x.idx != y.idx)
        return x.idx < y.idx ? -1 : 1;
    return 0;
}

static int mono_cmp(const Mono *x, const Mono *y) {
    uint32_t n = x->np < y->np ? x->np : y->np;

    for (uint32_t i = 0; i < n; i++) {
        int c = key_cmp(x->ps[i], y->ps[i]);
        if (c)
            return c;
    }
    if (x->np != y->np)
        return x->np < y->np ? -1 : 1;
    return 0;
}

static void key_sort(PKey *k, uint32_t n) {
    for (uint32_t i = 1; i < n; i++) {
        PKey v = k[i];
        uint32_t j = i;
        while (j > 0 && key_cmp(k[j - 1], v) > 0) {
            k[j] = k[j - 1];
            j--;
        }
        k[j] = v;
    }
}

static void mono_sort(Mono *m, size_t n) {
    for (size_t i = 1; i < n; i++) {
        Mono v = m[i];
        size_t j = i;
        while (j > 0 && mono_cmp(&m[j - 1], &v) > 0) {
            m[j] = m[j - 1];
            j--;
        }
        m[j] = v;
    }
}

static Arena *tc_arena(TyCtx *tc) { return tyctx_arena(tc); }

/* Sort, merge equal parameter multisets and drop zero terms. */
static bool poly_norm(TyCtx *tc, Mono *arr, size_t n, int64_t c, Poly *out) {
    size_t w = 0;

    mono_sort(arr, n);
    for (size_t i = 0; i < n; i++) {
        if (w > 0 && mono_cmp(&arr[w - 1], &arr[i]) == 0) {
            if (!add_i64(arr[w - 1].coef, arr[i].coef, &arr[w - 1].coef))
                return false;
        } else {
            arr[w++] = arr[i];
        }
    }
    {
        size_t k = 0;
        for (size_t i = 0; i < w; i++)
            if (arr[i].coef != 0)
                arr[k++] = arr[i];
        w = k;
    }
    out->m = w ? arr : NULL;
    out->nm = (uint32_t)w;
    out->c = c;
    (void)tc;
    return true;
}

/* ---- term <-> normal form ---- */

static bool term_poly(TyCtx *tc, const ConstTerm *t, Poly *out) {
    if (t->k == CONST_VAL) {
        out->m = NULL;
        out->nm = 0;
        out->c = val_of(t->val);
        return true;
    }
    if (t->k == CONST_PARAM) {
        Arena *a = tc_arena(tc);
        Mono *m = arena_alloc(a, sizeof *m);
        PKey *k = arena_alloc(a, sizeof *k);

        k->decl = t->decl;
        k->idx = t->idx;
        m->coef = 1;
        m->ps = k;
        m->np = 1;
        out->m = m;
        out->nm = 1;
        out->c = 0;
        return true;
    }
    {
        const Poly *p = reg_find(tc, t->nf_hash);

        if (!p)
            return false;
        *out = *p;
        return true;
    }
}

static uint64_t hash_key(PKey k) {
    uint64_t h = hash_u64((uint64_t)(uintptr_t)k.decl);
    return hash_combine(h, hash_u64(k.idx));
}

static uint64_t hash_poly(const Poly *p) {
    uint64_t h = hash_u64(TAG_POLY);

    h = hash_combine(h, hash_u64(p->nm));
    for (uint32_t i = 0; i < p->nm; i++) {
        h = hash_combine(h, hash_u64((uint64_t)p->m[i].coef));
        h = hash_combine(h, hash_u64(p->m[i].np));
        for (uint32_t j = 0; j < p->m[i].np; j++)
            h = hash_combine(h, hash_key(p->m[i].ps[j]));
    }
    return hash_combine(h, hash_u64((uint64_t)p->c));
}

static uint64_t hash_term(const ConstTerm *t) {
    if (t->k == CONST_VAL) {
        uint64_t h = hash_u64(TAG_VAL);
        return hash_combine(h, hash_u64(t->val));
    }
    if (t->k == CONST_PARAM) {
        uint64_t h = hash_u64(TAG_PARAM);
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)t->decl));
        return hash_combine(h, hash_u64(t->idx));
    }
    return t->nf_hash;
}

static const ConstTerm *term_from_poly(TyCtx *tc, const Poly *p) {
    if (p->nm == 0)
        return cterm_val(tc, bits_of(p->c));
    if (p->nm == 1 && p->c == 0 && p->m[0].coef == 1 && p->m[0].np == 1)
        return cterm_param(tc, p->m[0].ps[0].decl, p->m[0].ps[0].idx);
    {
        uint64_t h = hash_poly(p);
        reg_put(tc, h, p);
        return cterm_neutral(tc, h);
    }
}

/* ---- polynomial arithmetic ---- */

static bool poly_combine(TyCtx *tc, const Poly *a, const Poly *b, bool sub, Poly *out) {
    Arena *ar = tc_arena(tc);
    size_t n = (size_t)a->nm + b->nm;
    Mono *arr = n ? arena_alloc(ar, n * sizeof *arr) : NULL;
    size_t k = 0;
    int64_t c;

    for (uint32_t i = 0; i < a->nm; i++)
        arr[k++] = a->m[i];
    for (uint32_t i = 0; i < b->nm; i++) {
        Mono m = b->m[i];
        if (sub && !neg_i64(m.coef, &m.coef))
            return false;
        arr[k++] = m;
    }
    if (sub) {
        if (!sub_i64(a->c, b->c, &c))
            return false;
    } else if (!add_i64(a->c, b->c, &c)) {
        return false;
    }
    return poly_norm(tc, arr, k, c, out);
}

static bool poly_mul(TyCtx *tc, const Poly *a, const Poly *b, Poly *out) {
    Arena *ar = tc_arena(tc);
    size_t total = (size_t)a->nm * b->nm + a->nm + b->nm;
    Mono *arr = total ? arena_alloc(ar, total * sizeof *arr) : NULL;
    size_t k = 0;
    int64_t c;

    for (uint32_t i = 0; i < a->nm; i++) {
        Mono m = a->m[i];
        if (!mul_i64(m.coef, b->c, &m.coef))
            return false;
        arr[k++] = m;
    }
    for (uint32_t i = 0; i < b->nm; i++) {
        Mono m = b->m[i];
        if (!mul_i64(m.coef, a->c, &m.coef))
            return false;
        arr[k++] = m;
    }
    for (uint32_t i = 0; i < a->nm; i++) {
        for (uint32_t j = 0; j < b->nm; j++) {
            Mono m;
            if (!mul_i64(a->m[i].coef, b->m[j].coef, &m.coef))
                return false;
            m.np = a->m[i].np + b->m[j].np;
            m.ps = arena_alloc(ar, (size_t)m.np * sizeof *m.ps);
            for (uint32_t z = 0; z < a->m[i].np; z++)
                m.ps[z] = a->m[i].ps[z];
            for (uint32_t z = 0; z < b->m[j].np; z++)
                m.ps[a->m[i].np + z] = b->m[j].ps[z];
            key_sort(m.ps, m.np);
            arr[k++] = m;
        }
    }
    if (!mul_i64(a->c, b->c, &c))
        return false;
    return poly_norm(tc, arr, k, c, out);
}

/* ---- opaque neutral nodes ---- */

static bool const_is(const ConstTerm *t, int64_t v) {
    return t->k == CONST_VAL && val_of(t->val) == v;
}

static const ConstTerm *opaque(TyCtx *tc, CtOp op, const ConstTerm *a, const ConstTerm *b,
                               bool commutative) {
    uint64_t ha = hash_term(a), hb = hash_term(b);
    uint64_t h = hash_u64(TAG_OP);

    h = hash_combine(h, hash_u64((uint64_t)op));
    if (commutative && hb < ha) {
        uint64_t t = ha;
        ha = hb;
        hb = t;
    }
    h = hash_combine(h, ha);
    h = hash_combine(h, hb);
    return cterm_neutral(tc, h);
}

/* ---- entry point ---- */

const ConstTerm *cterm_arith(TyCtx *tc, CtOp op, const ConstTerm *a, const ConstTerm *b,
                             unsigned *err) {
    Poly pa, pb, r;

    if (err)
        *err = 0;
    if (!tc || !a || !b) {
        if (err)
            *err = E_300;
        return NULL;
    }

    switch (op) {
    case CTO_ADD:
    case CTO_SUB:
    case CTO_MUL: {
        bool both = term_poly(tc, a, &pa) && term_poly(tc, b, &pb);
        bool ok;

        if (both) {
            ok = op == CTO_MUL ? poly_mul(tc, &pa, &pb, &r)
                               : poly_combine(tc, &pa, &pb, op == CTO_SUB, &r);
            if (!ok) {
                if (err)
                    *err = E_300;
                return NULL;
            }
            return term_from_poly(tc, &r);
        }
        if (op == CTO_ADD) {
            if (const_is(a, 0))
                return b;
            if (const_is(b, 0))
                return a;
        } else if (op == CTO_SUB) {
            if (const_is(b, 0))
                return a;
        } else {
            if (const_is(a, 0) || const_is(b, 0))
                return cterm_val(tc, 0);
            if (const_is(a, 1))
                return b;
            if (const_is(b, 1))
                return a;
        }
        return opaque(tc, op, a, b, op != CTO_SUB);
    }
    case CTO_DIV:
    case CTO_REM:
        if (const_is(b, 0)) {
            if (err)
                *err = E_300;
            return NULL;
        }
        if (a->k == CONST_VAL && b->k == CONST_VAL) {
            int64_t x = val_of(a->val), y = val_of(b->val), z;

            if (y == -1 && x == INT64_MIN) {
                if (err)
                    *err = E_300;
                return NULL;
            }
            z = op == CTO_DIV ? x / y : x % y;
            return cterm_val(tc, bits_of(z));
        }
        return opaque(tc, op, a, b, false);
    default:
        if (err)
            *err = E_300;
        return NULL;
    }
}
