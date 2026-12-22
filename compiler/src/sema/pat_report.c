#include "sema/pat_int.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "base/base.h"

/* The report layer over the A12 pattern engine.
 *
 * pat_matrix.c decides usefulness, exhaustiveness and witnesses over a
 * pattern matrix. This file supplies the policy around it:
 *
 *   - coverage is taken over unguarded arms only (the engine drops guarded
 *     rows); a default keyword arm and a top-level wildcard are one
 *     all-wildcard row;
 *   - or-patterns are expanded by the engine, both in matrix rows and in a
 *     candidate arm;
 *   - a default/`_` arm that cannot match anything left by the earlier
 *     unguarded arms is E303 (default_redundant);
 *   - every other unreachable arm is recorded in `unreachable` for the borrowck
 *     unreachable_code lint;
 *   - a foreign enum declared `pragma(non_exhaustive)` needs a catch-all
 *     even when all of its current variants are listed (E322).
 *
 * E302's missing-case text comes straight from the engine's witnesses. */

static const Type *scrut_peel(const Type *t) {
    t = t ? ty_prune(t) : NULL;
    while (t) {
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
            t = ty_prune(t->elem);
            break;
        default:
            return t;
        }
    }
    return NULL;
}

/* A pattern that matches every value of the scrutinee, including a wildcard
   hidden in an or-pattern. Only such arms carry the E303 warning. */
static bool catch_all(const DPat *p) {
    if (!p || p->k == DP_WILD)
        return true;
    if (p->k == DP_OR) {
        for (uint32_t i = 0; i < p->nsub; i++)
            if (catch_all(p->sub[i]))
                return true;
    }
    return false;
}

static bool arm_catch_all(const DArm *arm) {
    return arm->is_default || catch_all(arm->pat);
}

static bool has_catch_all(const DArm *arms, uint32_t narms) {
    for (uint32_t i = 0; i < narms; i++)
        if (!arms[i].guarded && arm_catch_all(&arms[i]))
            return true;
    return false;
}

static bool foreign_nonexh(TyCtx *tc, const Type *scrut, const void *cur_unit) {
    const TyHost *h = tyctx_host(tc);
    const Type *t = scrut_peel(scrut);

    if (!h || !h->flags || !t || t->kind != TY_ADT || !t->decl)
        return false;
    return (h->flags(h->self, t->decl, cur_unit) & ADF_NONEXH_OUTSIDE) != 0;
}

/* ---- O(N log N) fast path for flat integer/char matches ----
 *
 * Maranget's matrix checks each arm against a fresh matrix of all earlier
 * arms, allocating O(N^2) interval cuts in the permanent type arena. On a
 * flat literal/range switch of 100k arms that blows up to gigabytes of RSS.
 * For flat integer/char matches (wildcards, ranges, and flat or-patterns),
 * maintain the covered biased intervals in a temporary AVL tree and sweep
 * all arms once in O(N log N) time and O(N) memory. */

typedef struct IvSeg { uint64_t lo, hi; } IvSeg;

typedef struct IvNode {
    uint64_t lo, hi;
    int h;
    struct IvNode *l, *r;
} IvNode;

typedef struct IvSet {
    IvNode *root;
    IvNode **pool;
    uint32_t npool, cappool;
    IvNode *free_list;
} IvSet;

static int iv_h(const IvNode *n) { return n ? n->h : 0; }

static void iv_upd(IvNode *n) {
    int lh = iv_h(n->l), rh = iv_h(n->r);
    n->h = (lh > rh ? lh : rh) + 1;
}

static IvNode *iv_rot_r(IvNode *y) {
    IvNode *x = y->l, *t = x->r;
    x->r = y;
    y->l = t;
    iv_upd(y);
    iv_upd(x);
    return x;
}

static IvNode *iv_rot_l(IvNode *x) {
    IvNode *y = x->r, *t = y->l;
    y->l = x;
    x->r = t;
    iv_upd(x);
    iv_upd(y);
    return y;
}

static IvNode *iv_bal(IvNode *n) {
    int bf;
    if (!n)
        return NULL;
    iv_upd(n);
    bf = iv_h(n->l) - iv_h(n->r);
    if (bf > 1) {
        if (iv_h(n->l->r) > iv_h(n->l->l))
            n->l = iv_rot_l(n->l);
        return iv_rot_r(n);
    }
    if (bf < -1) {
        if (iv_h(n->r->l) > iv_h(n->r->r))
            n->r = iv_rot_r(n->r);
        return iv_rot_l(n);
    }
    return n;
}

static IvNode *iv_alloc_node(IvSet *s, uint64_t lo, uint64_t hi) {
    IvNode *n;
    if (s->free_list) {
        n = s->free_list;
        s->free_list = n->r;
    } else {
        n = xmalloc(sizeof *n);
        if (s->npool == s->cappool) {
            s->cappool = s->cappool ? s->cappool * 2 : 64;
            s->pool = xrealloc(s->pool, (size_t)s->cappool * sizeof *s->pool);
        }
        s->pool[s->npool++] = n;
    }
    n->lo = lo;
    n->hi = hi;
    n->h = 1;
    n->l = n->r = NULL;
    return n;
}

static void iv_recycle(IvSet *s, IvNode *n) {
    n->l = NULL;
    n->r = s->free_list;
    s->free_list = n;
}

static void iv_free(IvSet *s) {
    for (uint32_t i = 0; i < s->npool; i++)
        free(s->pool[i]);
    free(s->pool);
    s->pool = NULL;
    s->npool = s->cappool = 0;
    s->free_list = NULL;
    s->root = NULL;
}

/* Returns true if [lo, hi] is completely covered by disjoint sorted intervals in n. */
static bool iv_covers(const IvNode *n, uint64_t lo, uint64_t hi) {
    while (n) {
        if (hi < n->lo)
            n = n->l;
        else if (lo > n->hi)
            n = n->r;
        else
            return n->lo <= lo && hi <= n->hi;
    }
    return false;
}

static IvNode *iv_pop_min(IvNode *n, IvNode **out) {
    if (!n->l) {
        *out = n;
        return n->r;
    }
    n->l = iv_pop_min(n->l, out);
    return iv_bal(n);
}

static IvNode *iv_del(IvSet *s, IvNode *n, uint64_t lo, uint64_t hi) {
    if (!n)
        return NULL;
    if (lo < n->lo) {
        n->l = iv_del(s, n->l, lo, hi);
    } else if (lo > n->lo) {
        n->r = iv_del(s, n->r, lo, hi);
    } else {
        IvNode *res;
        if (!n->l)
            res = n->r;
        else if (!n->r)
            res = n->l;
        else {
            IvNode *succ = NULL;
            IvNode *nr = iv_pop_min(n->r, &succ);
            succ->l = n->l;
            succ->r = nr;
            res = iv_bal(succ);
        }
        iv_recycle(s, n);
        return res;
    }
    return iv_bal(n);
}

static IvNode *iv_insert_raw(IvSet *s, IvNode *n, uint64_t lo, uint64_t hi) {
    if (!n)
        return iv_alloc_node(s, lo, hi);
    if (lo < n->lo)
        n->l = iv_insert_raw(s, n->l, lo, hi);
    else
        n->r = iv_insert_raw(s, n->r, lo, hi);
    return iv_bal(n);
}

/* Find any node that overlaps or is immediately adjacent to [lo, hi]. */
static IvNode *iv_find_touch(IvNode *n, uint64_t lo, uint64_t hi) {
    while (n) {
        if (hi < UINT64_MAX && hi + 1 < n->lo)
            n = n->l;
        else if (n->hi < UINT64_MAX && lo > n->hi + 1)
            n = n->r;
        else
            return n;
    }
    return NULL;
}

static void iv_add(IvSet *s, uint64_t lo, uint64_t hi) {
    IvNode *hit;

    while ((hit = iv_find_touch(s->root, lo, hi)) != NULL) {
        uint64_t hlo = hit->lo, hhi = hit->hi;

        if (hlo <= lo && hi <= hhi)
            return;
        if (hlo < lo)
            lo = hlo;
        if (hhi > hi)
            hi = hhi;
        s->root = iv_del(s, s->root, hlo, hhi);
    }
    s->root = iv_insert_raw(s, s->root, lo, hi);
}

static unsigned flat_prim_width(PrimKind p) {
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

static uint32_t flat_domain(const Type *scrut, IvSeg segs[2]) {
    const Type *t = scrut_peel(scrut);
    PrimKind p;
    unsigned w;

    if (!t || t->kind != TY_PRIM)
        return 0;
    p = (PrimKind)t->prim;
    if (p == P_CHAR) {
        segs[0] = (IvSeg){ 0, 0xD7FF };
        segs[1] = (IvSeg){ 0xE000, 0x10FFFF };
        return 2;
    }
    w = flat_prim_width(p);
    if (!w)
        return 0;
    segs[0].lo = 0;
    segs[0].hi = w >= 64 ? UINT64_MAX : ((uint64_t)1 << w) - 1;
    if (prim_is_signed(p)) {
        uint64_t half = (uint64_t)1 << (w - 1);

        segs[0].lo = (1ULL << 63) - half;
        segs[0].hi = (1ULL << 63) + half - 1;
    }
    return 1;
}

static bool is_flat_pat(const DPat *p) {
    if (!p || p->k == DP_WILD)
        return true;
    if (p->k == DP_RANGE)
        return p->lo <= p->hi;
    if (p->k == DP_OR) {
        for (uint32_t i = 0; i < p->nsub; i++)
            if (!is_flat_pat(p->sub[i]))
                return false;
        return true;
    }
    return false;
}

static bool flat_pat_useful(const IvSet *s, const IvSeg *segs, uint32_t nseg,
                            const DPat *p) {
    if (!p || p->k == DP_WILD) {
        for (uint32_t i = 0; i < nseg; i++)
            if (!iv_covers(s->root, segs[i].lo, segs[i].hi))
                return true;
        return false;
    }
    if (p->k == DP_RANGE) {
        for (uint32_t i = 0; i < nseg; i++) {
            uint64_t lo = p->lo > segs[i].lo ? p->lo : segs[i].lo;
            uint64_t hi = p->hi < segs[i].hi ? p->hi : segs[i].hi;

            if (lo <= hi && !iv_covers(s->root, lo, hi))
                return true;
        }
        return false;
    }
    if (p->k == DP_OR) {
        for (uint32_t i = 0; i < p->nsub; i++)
            if (flat_pat_useful(s, segs, nseg, p->sub[i]))
                return true;
        return false;
    }
    return true;
}

static void flat_pat_add(IvSet *s, const IvSeg *segs, uint32_t nseg,
                         const DPat *p) {
    if (!p || p->k == DP_WILD) {
        for (uint32_t i = 0; i < nseg; i++)
            iv_add(s, segs[i].lo, segs[i].hi);
        return;
    }
    if (p->k == DP_RANGE) {
        for (uint32_t i = 0; i < nseg; i++) {
            uint64_t lo = p->lo > segs[i].lo ? p->lo : segs[i].lo;
            uint64_t hi = p->hi < segs[i].hi ? p->hi : segs[i].hi;

            if (lo <= hi)
                iv_add(s, lo, hi);
        }
        return;
    }
    if (p->k == DP_OR) {
        for (uint32_t i = 0; i < p->nsub; i++)
            flat_pat_add(s, segs, nseg, p->sub[i]);
    }
}

static char *flat_range_str(Arena *a, const Type *t, uint64_t lo, uint64_t hi) {
    const char *tn = "int";
    bool sig = false;
    char tmp[128];
    int n;

    if (t && t->kind == TY_PRIM) {
        tn = prim_name((PrimKind)t->prim);
        sig = prim_is_signed((PrimKind)t->prim);
    }
    if (sig) {
        int64_t slo = (int64_t)(lo ^ (1ULL << 63));
        int64_t shi = (int64_t)(hi ^ (1ULL << 63));

        n = snprintf(tmp, sizeof tmp, "%s %lld..=%lld", tn,
                     (long long)slo, (long long)shi);
    } else {
        n = snprintf(tmp, sizeof tmp, "%s %llu..=%llu", tn,
                     (unsigned long long)lo, (unsigned long long)hi);
    }
    if (n < 0)
        return arena_strndup(a, "", 0);
    return arena_strndup(a, tmp, (size_t)n < sizeof tmp ? (size_t)n : sizeof tmp - 1);
}

static void flat_collect_gaps(const IvNode *n, uint64_t *cur, uint64_t end,
                              bool *done, Arena *a, const Type *t,
                              const char **out, uint32_t *nout) {
    if (!n || *done || *nout >= PAT_WITNESS_MAX)
        return;
    flat_collect_gaps(n->l, cur, end, done, a, t, out, nout);
    if (*done || *nout >= PAT_WITNESS_MAX)
        return;
    if (n->hi < *cur)
        goto right;
    if (n->lo > end) {
        *done = true;
        return;
    }
    if (*cur < n->lo) {
        out[(*nout)++] = flat_range_str(a, t, *cur, n->lo - 1);
        if (*nout >= PAT_WITNESS_MAX) {
            *done = true;
            return;
        }
    }
    if (n->hi >= end || n->hi == UINT64_MAX) {
        *done = true;
        return;
    }
    *cur = n->hi + 1;
right:
    flat_collect_gaps(n->r, cur, end, done, a, t, out, nout);
}

static bool pat_analyze_flat(TyCtx *tc, const void *cur_unit,
                             const DArm *arms, uint32_t narms,
                             const Type *scrut, PatResult *out) {
    IvSeg segs[2];
    uint32_t nseg = flat_domain(scrut, segs);
    IvSet set = { 0 };
    Arena *a;
    uint32_t *un, nun = 0;
    bool exh = true;

    if (!nseg || narms < 32)
        return false;
    for (uint32_t i = 0; i < narms; i++)
        if (!arms[i].is_default && !is_flat_pat(arms[i].pat))
            return false;

    a = tyctx_arena(tc);
    un = arena_alloc(a, (size_t)narms * sizeof *un);
    memset(out, 0, sizeof *out);

    for (uint32_t i = 0; i < narms; i++) {
        bool useful = arms[i].is_default
                          ? flat_pat_useful(&set, segs, nseg, NULL)
                          : flat_pat_useful(&set, segs, nseg, arms[i].pat);

        if (!useful) {
            if (arm_catch_all(&arms[i]))
                out->default_redundant = true;
            else
                un[nun++] = i;
        }
        if (!arms[i].guarded) {
            if (arms[i].is_default)
                flat_pat_add(&set, segs, nseg, NULL);
            else
                flat_pat_add(&set, segs, nseg, arms[i].pat);
        }
    }
    out->nunreachable = nun;
    out->unreachable = nun ? un : NULL;

    for (uint32_t i = 0; i < nseg; i++)
        if (!iv_covers(set.root, segs[i].lo, segs[i].hi)) {
            exh = false;
            break;
        }
    out->exhaustive = exh;

    if (!exh) {
        const char **missing = arena_alloc(a, PAT_WITNESS_MAX * sizeof *missing);
        const Type *t = scrut_peel(scrut);
        uint32_t nmiss = 0;

        for (uint32_t i = 0; i < nseg && nmiss < PAT_WITNESS_MAX; i++) {
            uint64_t cur = segs[i].lo;
            bool done = false;

            flat_collect_gaps(set.root, &cur, segs[i].hi, &done, a, t,
                              missing, &nmiss);
            if (!done && nmiss < PAT_WITNESS_MAX && cur <= segs[i].hi)
                missing[nmiss++] = flat_range_str(a, t, cur, segs[i].hi);
        }
        out->nmissing = nmiss;
        out->missing = nmiss ? missing : NULL;
    }

    out->nonexh_needs_default = foreign_nonexh(tc, scrut, cur_unit) &&
                                !has_catch_all(arms, narms);
    iv_free(&set);
    return true;
}

PatResult pat_analyze(TyCtx *tc, const Interner *names, const void *cur_unit,
                      const DArm *arms, uint32_t narms, const Type *scrut) {
    PatResult r = {0};
    Arena *a = tyctx_arena(tc);
    uint32_t *un;
    uint32_t nun = 0;

    (void)names;

    if (pat_analyze_flat(tc, cur_unit, arms, narms, scrut, &r))
        return r;

    un = narms ? arena_alloc(a, (size_t)narms * sizeof *un) : NULL;

    r.exhaustive = pat_matrix_exhaustive(tc, arms, narms, scrut);

    for (uint32_t i = 0; i < narms; i++) {
        if (pat_matrix_arm_useful(tc, arms, narms, scrut, i))
            continue;
        if (arm_catch_all(&arms[i]))
            r.default_redundant = true;
        else
            un[nun++] = i;
    }
    r.nunreachable = nun;
    r.unreachable = nun ? un : NULL;

    if (!r.exhaustive) {
        const char **missing = NULL;

        r.nmissing = pat_matrix_missing(tc, arms, narms, scrut, &missing);
        r.missing = missing;
    }

    r.nonexh_needs_default = foreign_nonexh(tc, scrut, cur_unit) &&
                             !has_catch_all(arms, narms);
    return r;
}
