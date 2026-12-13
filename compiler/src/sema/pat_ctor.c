#include "sema/pat_int.h"

#include <stdlib.h>

/* Constructor splitting for the pattern matrix.
 *
 * A column is split into the constructors that inhabit the scrutinee type:
 *
 *   - an integer or `char` domain is partitioned into intervals whose
 *     endpoints are the edges of the ranges that occur in the column; the
 *     partition always covers the whole domain, so a missing interval is a
 *     usable witness;
 *   - an enum yields one constructor per variant, with the payload arity and
 *     field types taken from the TyHost (void payloads are erased);
 *   - `bool` yields `false` and `true`;
 *   - structs, tuples and borrows yield one constructor with their fields or
 *     pointee, and are never a source of non-exhaustiveness;
 *   - everything else (floats, strings, opaque declarations, type variables)
 *     has no constructors and can only be covered by a default.
 *
 * Interval keys are already biased by pat_bias (intrange.c): unsigned
 * domains are [0, 2**bits - 1] and signed ones are the same width window
 * around 2**63.  `char` is a Unicode scalar, so its domain skips the
 * surrogate range.
 *
 * Or-patterns are expanded by the caller before the matrix is built, so a head
 * pattern here is a single constructor or a wildcard (NULL or DP_WILD).
 *
 * pat_int.h carries the declarations shared with pat_matrix.c and the
 * pat_ctor unit test; pat.h declares only the analysis entry points. */

/* ------------------------------------------------------------------ */
/* domains                                                             */

typedef struct Seg { uint64_t lo, hi; } Seg;

/* C99 minimum widths (Q83, §4.1): fixed-width primitives are exact, the
   `c_*` family and usize/isize use the smallest width C99 guarantees. */
static unsigned prim_width(PrimKind p) {
    switch (p) {
    case P_I8: case P_U8: case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
        return 8;
    case P_I16: case P_U16: case P_C_SHORT: case P_C_USHORT:
    case P_C_INT: case P_C_UINT: case P_ISIZE: case P_USIZE: case P_C_SSIZE:
        return 16;
    case P_I32: case P_U32: case P_C_LONG: case P_C_ULONG:
        return 32;
    case P_I64: case P_U64: case P_C_LLONG: case P_C_ULLONG:
        return 64;
    default:
        return 0;
    }
}

static uint64_t width_max(unsigned bits) {
    return bits >= 64 ? UINT64_MAX : ((uint64_t)1 << bits) - 1;
}

/* pat_bias maps signed values with the 64-bit sign bit, so their domain is a
   width-sized window in the upper half. */
static Seg prim_seg(PrimKind p) {
    unsigned w = prim_width(p);
    Seg s = { 0, width_max(w) };

    if (w && prim_is_signed(p)) {
        uint64_t half = (uint64_t)1 << (w - 1);

        s.lo = (1ULL << 63) - half;
        s.hi = (1ULL << 63) + half - 1;
    }
    return s;
}

static int cmp_u64(const void *pa, const void *pb) {
    uint64_t a = *(const uint64_t *)pa, b = *(const uint64_t *)pb;
    return (a > b) - (a < b);
}

static uint32_t uniq_u64(uint64_t *a, uint32_t n) {
    uint32_t i, m = 0;
    for (i = 0; i < n; i++)
        if (m == 0 || a[i] != a[m - 1])
            a[m++] = a[i];
    return m;
}

static uint32_t seg_intervals(const uint64_t *cuts, uint32_t ncuts, const Seg *s) {
    uint32_t i, k = 1;
    for (i = 0; i < ncuts; i++)
        if (cuts[i] > s->lo && cuts[i] <= s->hi)
            k++;
    return k;
}

/* Partition the given segments at every observed range edge.  The result is
   the full universe of elementary intervals, including gaps no pattern
   covers, which is what witness construction needs. */
static void split_intervals(TyCtx *tc, const Seg *segs, uint32_t nseg,
                            const DPat *const *heads, uint32_t nheads,
                            PatCtorSet *set) {
    Arena *a = tyctx_arena(tc);
    uint64_t *cuts;
    uint32_t ncuts = 0, cap, i, s, total = 0;

    cap = nheads > (UINT32_MAX / 2) - 1 ? (UINT32_MAX / 2) - 1 : nheads;
    cuts = arena_alloc(a, ((size_t)cap * 2 + 1) * sizeof *cuts);

    for (i = 0; i < cap; i++) {
        const DPat *p = heads[i];
        uint64_t lo, hi;
        if (!p || p->k != DP_RANGE || p->lo > p->hi)
            continue;
        lo = p->lo;
        hi = p->hi;
        cuts[ncuts++] = lo;
        if (hi != UINT64_MAX)
            cuts[ncuts++] = hi + 1;
    }

    qsort(cuts, ncuts, sizeof *cuts, cmp_u64);
    ncuts = uniq_u64(cuts, ncuts);

    for (s = 0; s < nseg; s++)
        total += seg_intervals(cuts, ncuts, &segs[s]);

    set->v = arena_alloc(a, (size_t)total * sizeof *set->v);
    set->n = 0;
    set->covers = true;

    for (s = 0; s < nseg; s++) {
        uint64_t cur = segs[s].lo;
        for (i = 0; i < ncuts; i++) {
            uint64_t c = cuts[i];
            if (c <= cur || c > segs[s].hi)
                continue;
            set->v[set->n].k = PC_INT;
            set->v[set->n].lo = cur;
            set->v[set->n].hi = c - 1;
            set->n++;
            cur = c;
        }
        set->v[set->n].k = PC_INT;
        set->v[set->n].lo = cur;
        set->v[set->n].hi = segs[s].hi;
        set->n++;
    }
}

/* ------------------------------------------------------------------ */
/* constructors                                                        */

static void no_ctors(PatCtorSet *set) {
    set->n = 0;
    set->v = NULL;
    set->covers = false;
}

static const Type **dup_elem(Arena *a, const Type *t) {
    const Type **p = arena_alloc(a, sizeof *p);
    p[0] = t->elem;
    return p;
}

/* A struct, tuple or borrow: one constructor whose fields (or pointee) are the
   specialization columns.  Returns false when the type has no such shape. */
static bool single_ctor(TyCtx *tc, const Type *t, PatCtor *c) {
    const TyHost *h = tyctx_host(tc);
    Arena *a = tyctx_arena(tc);

    c->k = PC_SINGLE;
    c->variant = 0;
    c->value = false;
    c->lo = c->hi = 0;

    switch (t->kind) {
    case TY_TUPLE:
        c->nsub = t->n;
        c->subty = t->kids;
        return true;
    case TY_PTR: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
        c->nsub = 1;
        c->subty = dup_elem(a, t);
        return true;
    case TY_ADT: {
        uint32_t i, n;
        const Type **sub;
        if (!h || !h->nfields)
            return false;
        n = h->nfields(h->self, t);
        sub = n ? arena_alloc(a, (size_t)n * sizeof *sub) : NULL;
        for (i = 0; i < n; i++)
            sub[i] = h->field(h->self, t, i);
        c->nsub = n;
        c->subty = sub;
        return true;
    }
    default:
        return false;
    }
}

static void variant_ctors(TyCtx *tc, const Type *t, uint32_t nv, PatCtorSet *set) {
    const TyHost *h = tyctx_host(tc);
    Arena *a = tyctx_arena(tc);
    uint32_t v;

    set->v = arena_alloc(a, (size_t)nv * sizeof *set->v);
    set->n = nv;
    set->covers = true;

    for (v = 0; v < nv; v++) {
        PatCtor *c = &set->v[v];
        uint32_t i, n = h->variant_nfields ? h->variant_nfields(h->self, t, v) : 0;
        const Type **sub = n ? arena_alloc(a, (size_t)n * sizeof *sub) : NULL;
        for (i = 0; i < n; i++)
            sub[i] = h->variant_field(h->self, t, v, i);
        c->k = PC_VARIANT;
        c->variant = v;
        c->value = false;
        c->lo = c->hi = 0;
        c->nsub = n;
        c->subty = sub;
    }
}

/* One leading borrow is peeled from a column type, exactly as pat_check peels
   it from a pattern position (see peel_borrow in pat_check.c): no pattern
   form matches a borrow itself, `&s`/`^s` are transparent, so the matrix must
   split the value type.  Without this a `ref(T)` column offered one pointee
   column while the pattern it heads was written against `T` (a struct pattern
   with N fields, a variant arm, or an integer literal), so the arm matched no
   constructor and a valid exhaustive match was reported as non-exhaustive
   with every arm unreachable. */
static const Type *peel_borrow(const Type *t) {
    t = t ? ty_prune(t) : NULL;
    if (t && (t->kind == TY_REF || t->kind == TY_MUT))
        t = ty_prune(t->elem);
    return t;
}

PatCtorSet pat_ctor_split(TyCtx *tc, const Type *scrut, const DPat *const *heads,
                          uint32_t nheads) {
    PatCtorSet set;
    Arena *a = tyctx_arena(tc);

    no_ctors(&set);
    if (!scrut)
        return set;
    scrut = peel_borrow(scrut);

    if (scrut->kind == TY_PRIM) {
        PrimKind p = (PrimKind)scrut->prim;
        if (p == P_BOOL) {
            set.v = arena_alloc(a, 2 * sizeof *set.v);
            set.n = 2;
            set.covers = true;
            set.v[0].k = PC_BOOL;
            set.v[0].value = false;
            set.v[1].k = PC_BOOL;
            set.v[1].value = true;
            return set;
        }
        if (p == P_CHAR) {
            static const Seg chseg[2] = { {0, 0xD7FF}, {0xE000, 0x10FFFF} };
            split_intervals(tc, chseg, 2, heads, nheads, &set);
            return set;
        }
        {
            unsigned w = prim_width(p);

            if (w) {
                Seg seg = prim_seg(p);

                split_intervals(tc, &seg, 1, heads, nheads, &set);
            }
        }
        return set;
    }

    if (scrut->kind == TY_ADT) {
        const TyHost *h = tyctx_host(tc);
        uint32_t nv;

        /* An opaque declaration exposes no constructors even when the host can
           report a variant count (ADF_OPAQUE, types.h). */
        if (h && h->flags && (h->flags(h->self, scrut->decl, NULL) & ADF_OPAQUE))
            return set;
        nv = (h && h->nvariants) ? h->nvariants(h->self, scrut->decl) : 0;
        if (nv)
            variant_ctors(tc, scrut, nv, &set);
        else {
            PatCtor c;
            if (single_ctor(tc, scrut, &c)) {
                set.v = arena_alloc(a, sizeof *set.v);
                set.v[0] = c;
                set.n = 1;
                set.covers = true;
            }
        }
        return set;
    }

    if (scrut->kind == TY_TUPLE || scrut->kind == TY_PTR || scrut->kind == TY_OWN ||
        scrut->kind == TY_GC || scrut->kind == TY_REF || scrut->kind == TY_MUT) {
        PatCtor c;
        if (single_ctor(tc, scrut, &c)) {
            set.v = arena_alloc(a, sizeof *set.v);
            set.v[0] = c;
            set.n = 1;
            set.covers = true;
        }
    }
    return set;
}

/* ------------------------------------------------------------------ */
/* specialisation and the default matrix                               */

/* Whether a head pattern matches constructor `c`.  Wildcards match every
   constructor; a range matches an elementary interval when they overlap.
   Opaque and or-patterns are never head constructors of a split column. */
bool pat_ctor_match(const DPat *p, const PatCtor *c) {
    if (!p)
        return true;
    switch (p->k) {
    case DP_WILD:
        return true;
    case DP_RANGE:
        return c->k == PC_INT && p->lo <= c->hi && c->lo <= p->hi;
    case DP_BOOL:
        return c->k == PC_BOOL && ((p->variant != 0) == c->value);
    case DP_VARIANT:
        return c->k == PC_VARIANT && p->variant == c->variant;
    case DP_SINGLE:
        return c->k == PC_SINGLE;
    default:
        return false;
    }
}

static DPat *wild(Arena *a, const Type *ty) {
    DPat *p = arena_alloc(a, sizeof *p);
    p->k = DP_WILD;
    p->ty = ty;
    return p;
}

/* Specialise one row by `c`: on a match, `*sub` is the row's sub-patterns (one
   fresh wildcard per field for a wildcard row) and true is returned.  On a
   mismatch the row is dropped and false is returned. */
bool pat_ctor_specialize(Arena *a, const DPat *row, const PatCtor *c,
                         DPat ***sub, uint32_t *nsub) {
    uint32_t i;

    *sub = NULL;
    *nsub = 0;

    if (!row || row->k == DP_WILD) {
        if (c->nsub) {
            DPat **w = arena_alloc(a, (size_t)c->nsub * sizeof *w);
            for (i = 0; i < c->nsub; i++)
                w[i] = wild(a, c->subty ? c->subty[i] : NULL);
            *sub = w;
        }
        *nsub = c->nsub;
        return true;
    }

    if (!pat_ctor_match(row, c))
        return false;

    if (row->nsub == c->nsub) {
        *sub = row->sub;
        *nsub = row->nsub;
        return true;
    }

    /* A constructor whose payload was erased (a `void` field) has arity 0
       while the written pattern still carries a subpattern, e.g. `Ok(_)`.
       Re-shape the row to the constructor's arity; without this the
       specialization below indexed a zero-length row and aborted. */
    if (c->nsub) {
        DPat **w = arena_alloc(a, (size_t)c->nsub * sizeof *w);

        for (i = 0; i < c->nsub; i++)
            w[i] = (row->sub && i < row->nsub) ? row->sub[i]
                                               : wild(a, c->subty ? c->subty[i] : NULL);
        *sub = w;
    } else {
        *sub = NULL;
    }
    *nsub = c->nsub;
    return true;
}

/* The default matrix keeps only rows whose head is a wildcard; the caller
   also applies this to `_` arms and to `default`. */
bool pat_ctor_is_default(const DPat *p) {
    return p && p->k == DP_WILD;
}
