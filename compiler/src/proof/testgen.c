#include "testgen.h"

#include <string.h>

/* SplitMix64 (spec/rules.md §B.2, Q92). */
uint64_t rng_next(Rng *r) {
    uint64_t z = (r->s += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

uint64_t fnv1a64(const char *bytes, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    size_t i;

    for (i = 0; i < n; i++) {
        h ^= (uint8_t)bytes[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

Rng rng_for_obl(uint64_t build_seed, const char *qname) {
    Rng r;
    size_t len = qname ? strlen(qname) : 0;

    r.s = build_seed ^ fnv1a64(qname ? qname : "", len);
    return r;
}

static bool ty_dom_size(const Core *c, CId ty, uint64_t *out) {
    CTyKind tk = core_ty_kind(c, ty);
    unsigned bits = 0;
    bool sgn = false;

    if (tk == CTY_BOOL) {
        *out = 2;
        return true;
    }
    if (tk == CTY_UNIT) {
        *out = 1;
        return true;
    }
    if (core_ty_is_int(c, ty, &bits, &sgn)) {
        if (bits > 20)
            return false;
        *out = UINT64_C(1) << bits;
        return true;
    }
    if (tk == CTY_ENUM) {
        const CNode *nd = core_get(c, ty);
        const CEnumDecl *ed = nd ? core_find_enum(c, nd->name) : NULL;
        if (ed && ed->nvariants > 0) {
            uint32_t i;
            for (i = 0; i < ed->nvariants; i++)
                if (ed->variants[i].npayload > 0)
                    return false;
            *out = ed->nvariants;
            return true;
        }
    }
    return false;
}

bool dom_size(const Core *c, const CId *ptys, uint32_t np, uint64_t *out) {
    uint64_t total = 1;
    uint32_t i;

    for (i = 0; i < np; i++) {
        uint64_t sz = 0;
        if (!ty_dom_size(c, ptys[i], &sz))
            return false;
        if (sz > 0 && total > TESTGEN_ALL_CAP / sz)
            return false;
        total *= sz;
        if (total > TESTGEN_ALL_CAP)
            return false;
    }
    *out = total;
    return true;
}

static uint32_t int_boundary_count(unsigned bits, bool sgn) {
    (void)bits;
    return sgn ? 5u : 4u; /* signed: 0, 1, -1, MIN, MAX; unsigned: 0, 1, MAX-1, MAX */
}

uint32_t boundary_count(const Core *c, const CId *ptys, uint32_t np) {
    uint32_t best = 0, i;

    for (i = 0; i < np; i++) {
        unsigned bits = 0;
        bool sgn = false;
        if (core_ty_is_int(c, ptys[i], &bits, &sgn)) {
            uint32_t b = int_boundary_count(bits, sgn);
            if (b > best)
                best = b;
        } else if (core_ty_kind(c, ptys[i]) == CTY_BOOL) {
            if (2u > best)
                best = 2u;
        }
    }
    return best;
}

Val *gen_boundary(ProofCx *pcx, CId ty, uint32_t index) {
    Core *c = pcx->core;
    Arena *ar = pcx->ar;
    unsigned bits = 0;
    bool sgn = false;

    if (core_ty_kind(c, ty) == CTY_BOOL)
        return val_bool(ar, (index & 1u) != 0);
    if (core_ty_is_int(c, ty, &bits, &sgn)) {
        uint64_t m = io_mask(bits);
        uint64_t smin = UINT64_C(1) << (bits - 1);
        uint64_t smax = smin - 1;
        if (sgn) {
            uint64_t bvals[5] = { 0, 1, m, smin, smax };
            return val_int(ar, bvals[index % 5u], bits, true);
        } else {
            uint64_t bvals[4] = { 0, 1, m - 1, m };
            return val_int(ar, bvals[index % 4u], bits, false);
        }
    }
    return val_unit(ar);
}

Val *gen_value(ProofCx *pcx, Rng *rng, CId ty, unsigned max_len) {
    Core *c = pcx->core;
    Arena *ar = pcx->ar;
    CTyKind tk = core_ty_kind(c, ty);
    unsigned bits = 0;
    bool sgn = false;
    uint32_t i;

    if (tk == CTY_BOOL)
        return val_bool(ar, (rng_next(rng) & 1u) != 0);
    if (tk == CTY_CHAR) {
        uint32_t cp = (uint32_t)(rng_next(rng) % 95u) + 32u;
        return val_char(ar, cp);
    }
    if (tk == CTY_UNIT)
        return val_unit(ar);
    if (core_ty_is_int(c, ty, &bits, &sgn))
        return val_int(ar, rng_next(rng), bits, sgn);
    if (tk == CTY_STR) {
        uint32_t len = max_len ? (uint32_t)(rng_next(rng) % (max_len + 1u)) : 0;
        uint8_t *buf = (uint8_t *)arena_alloc(ar, len + 1);
        for (i = 0; i < len; i++)
            buf[i] = (uint8_t)(32u + (rng_next(rng) % 95u));
        buf[len] = 0;
        return val_str(ar, buf, len);
    }
    if (tk == CTY_SLICE) {
        const CNode *nd = core_get(c, ty);
        CId el_ty = (nd && nd->n) ? nd->kid[0] : 0;
        uint32_t len = max_len ? (uint32_t)(rng_next(rng) % (max_len + 1u)) : 0;
        Val **el = len ? (Val **)arena_alloc(ar, len * sizeof *el) : NULL;
        for (i = 0; i < len; i++)
            el[i] = gen_value(pcx, rng, el_ty, max_len / 2);
        return val_agg(ar, V_SLICE, el, len);
    }
    if (tk == CTY_ARRAY) {
        const CNode *nd = core_get(c, ty);
        CId el_ty = (nd && nd->n) ? nd->kid[0] : 0;
        uint32_t len = nd ? (uint32_t)nd->lit : 0;
        Val **el = len ? (Val **)arena_alloc(ar, len * sizeof *el) : NULL;
        for (i = 0; i < len; i++)
            el[i] = gen_value(pcx, rng, el_ty, max_len / 2);
        return val_agg(ar, V_AGG, el, len);
    }
    if (tk == CTY_TUPLE) {
        const CNode *nd = core_get(c, ty);
        Val **el = (nd && nd->n) ? (Val **)arena_alloc(ar, nd->n * sizeof *el) : NULL;
        for (i = 0; nd && i < nd->n; i++)
            el[i] = gen_value(pcx, rng, nd->kid[i], max_len);
        return val_agg(ar, V_AGG, el, nd ? nd->n : 0);
    }
    if (tk == CTY_ENUM) {
        const CNode *nd = core_get(c, ty);
        const CEnumDecl *ed = nd ? core_find_enum(c, nd->name) : NULL;
        if (ed && ed->nvariants > 0) {
            uint32_t vi = (uint32_t)(rng_next(rng) % ed->nvariants);
            const CEnumVariant *ev = &ed->variants[vi];
            Val **el = ev->npayload ? (Val **)arena_alloc(ar, ev->npayload * sizeof *el) : NULL;
            for (i = 0; i < ev->npayload; i++)
                el[i] = gen_value(pcx, rng, ev->payload[i], max_len);
            return val_variant(ar, ev->disc, el, ev->npayload);
        }
    }
    return val_unit(ar);
}

static Val *nth_dom_val(ProofCx *pcx, CId ty, uint64_t idx) {
    Core *c = pcx->core;
    Arena *ar = pcx->ar;
    CTyKind tk = core_ty_kind(c, ty);
    unsigned bits = 0;
    bool sgn = false;

    if (tk == CTY_BOOL)
        return val_bool(ar, idx != 0);
    if (tk == CTY_UNIT)
        return val_unit(ar);
    if (core_ty_is_int(c, ty, &bits, &sgn)) {
        if (!sgn)
            return val_int(ar, idx, bits, false);
        /* Ascending signed order: MIN .. MAX */
        {
            int64_t smin = -(INT64_C(1) << (bits - 1));
            return val_int(ar, (uint64_t)(smin + (int64_t)idx), bits, true);
        }
    }
    if (tk == CTY_ENUM) {
        const CNode *nd = core_get(c, ty);
        const CEnumDecl *ed = nd ? core_find_enum(c, nd->name) : NULL;
        if (ed && idx < ed->nvariants)
            return val_variant(ar, ed->variants[idx].disc, NULL, 0);
    }
    return val_unit(ar);
}

bool test_input(ProofCx *pcx, const Obl *obl, const Domain *dom,
                Rng *rng, uint64_t index, Val **args) {
    uint32_t i;
    unsigned max_len = pcx->opt ? pcx->opt->max_len : PROOF_DEFAULT_MAX_LEN;

    if (!obl || !dom)
        return false;
    if (dom->k == D_ALL) {
        uint64_t rem = index;
        /* Last parameter varies fastest (spec/rules.md §B.2). */
        for (i = obl->np; i > 0; i--) {
            uint64_t sz = 1;
            if (!ty_dom_size(pcx->core, obl->ptys[i - 1], &sz) || sz == 0)
                return false;
            args[i - 1] = nth_dom_val(pcx, obl->ptys[i - 1], rem % sz);
            rem /= sz;
        }
        return true;
    }
    if (dom->k == D_RANGE && obl->np == 1) {
        unsigned bits = 32;
        bool sgn = true;
        (void)core_ty_is_int(pcx->core, obl->ptys[0], &bits, &sgn);
        args[0] = val_int(pcx->ar, (uint64_t)(dom->lo + (int64_t)index), bits, sgn);
        return true;
    }
    /* D_SAMPLE: boundary inputs first, then SplitMix64 samples. */
    {
        uint32_t b = boundary_count(pcx->core, obl->ptys, obl->np);
        for (i = 0; i < obl->np; i++) {
            if (index < b)
                args[i] = gen_boundary(pcx, obl->ptys[i], (uint32_t)index);
            else
                args[i] = gen_value(pcx, rng, obl->ptys[i], max_len);
        }
        return true;
    }
}
