#include "sema/pat_int.h"

#include <stdarg.h>
#include <string.h>

/* Usefulness, exhaustiveness and witness construction over a pattern matrix.
 *
 * The matrix has one column per scrutinee component and one row per unguarded
 * arm.  Rows are specialized and defaulted exactly as in Maranget's algorithm:
 * the constructors of a column come from pat_ctor_split, guarded arms never
 * enter the matrix, a default arm is an all-wildcard row, and an or-pattern is
 * expanded into one row per alternative as soon as it reaches a column head.
 *
 * Witnesses are built from the same recursion.  A missing constructor is
 * reported with its sub-witnesses; an unrepresentable value (float, string,
 * opaque declaration, type variable) is reported as `default`.  The witness
 * list is bounded so a pathological pattern cannot produce unbounded text. */

typedef struct PMat {
    uint32_t nr, nc;
    const DPat ***row;
    const Type **colty;
} PMat;

typedef struct WitRow {
    uint32_t n;
    PatWitness **col;
} WitRow;

typedef struct WitRows {
    uint32_t n;
    WitRow v[PAT_WITNESS_MAX];
} WitRows;

enum { PAT_WITNESS_DEPTH = 64, PAT_MAX_DEPTH = 128 };

/* ------------------------------------------------------------------ */
/* small helpers                                                       */

static DPat *mk_wild(Arena *a, const Type *ty) {
    DPat *p = arena_alloc(a, sizeof *p);

    p->k = DP_WILD;
    p->ty = ty;
    return p;
}

static bool is_wild(const DPat *p) {
    return !p || p->k == DP_WILD;
}

static bool all_head_wild(const PMat *m) {
    for (uint32_t i = 0; i < m->nr; i++)
        if (!pat_ctor_is_default(m->row[i][0]))
            return false;
    return true;
}

/* ------------------------------------------------------------------ */
/* matrix construction and transformations                             */

static PMat mat_arms(Arena *a, const DArm *arms, uint32_t narms,
                     const Type *scrut) {
    PMat m;
    uint32_t n = 0;

    for (uint32_t i = 0; i < narms; i++)
        if (!arms[i].guarded)
            n++;

    m.nr = 0;
    m.nc = 1;
    m.row = n ? arena_alloc(a, (size_t)n * sizeof *m.row) : NULL;
    m.colty = arena_alloc(a, sizeof *m.colty);
    m.colty[0] = scrut;

    for (uint32_t i = 0; i < narms; i++) {
        const DPat **r;

        if (arms[i].guarded)
            continue;
        r = arena_alloc(a, sizeof *r);
        r[0] = (arms[i].is_default || !arms[i].pat) ? mk_wild(a, scrut)
                                                    : arms[i].pat;
        m.row[m.nr++] = r;
    }
    return m;
}

static void expand_or(Arena *a, PMat *m) {
    if (m->nc == 0)
        return;
    for (;;) {
        const DPat ***old = m->row;
        uint32_t oldn = m->nr;
        uint32_t total = 0, k = 0;
        bool any = false;

        for (uint32_t i = 0; i < oldn; i++) {
            const DPat *head = old[i][0];

            if (head && head->k == DP_OR) {
                any = true;
                total += head->nsub;
            } else {
                total++;
            }
        }
        if (!any)
            return;

        m->row = total ? arena_alloc(a, (size_t)total * sizeof *m->row) : NULL;
        for (uint32_t i = 0; i < oldn; i++) {
            const DPat *head = old[i][0];

            if (head && head->k == DP_OR) {
                for (uint32_t j = 0; j < head->nsub; j++) {
                    const DPat **r = arena_alloc(a, (size_t)m->nc * sizeof *r);

                    r[0] = head->sub[j];
                    for (uint32_t c = 1; c < m->nc; c++)
                        r[c] = old[i][c];
                    m->row[k++] = r;
                }
            } else {
                m->row[k++] = old[i];
            }
        }
        m->nr = k;
    }
}

static PMat mat_specialize(Arena *a, const PMat *m, const PatCtor *c) {
    PMat out;
    uint32_t n = 0;

    out.nr = 0;
    out.nc = m->nc - 1 + c->nsub;
    out.row = m->nr ? arena_alloc(a, (size_t)m->nr * sizeof *out.row) : NULL;
    out.colty = out.nc ? arena_alloc(a, (size_t)out.nc * sizeof *out.colty)
                       : NULL;
    for (uint32_t i = 0; i < c->nsub; i++)
        out.colty[i] = c->subty ? c->subty[i] : NULL;
    for (uint32_t i = 1; i < m->nc; i++)
        out.colty[c->nsub + i - 1] = m->colty[i];

    for (uint32_t i = 0; i < m->nr; i++) {
        DPat **sub;
        uint32_t nsub;
        const DPat **r;

        if (!pat_ctor_specialize(a, m->row[i][0], c, &sub, &nsub))
            continue;
        r = out.nc ? arena_alloc(a, (size_t)out.nc * sizeof *r) : NULL;
        for (uint32_t j = 0; j < nsub; j++)
            r[j] = sub[j];
        for (uint32_t j = 1; j < m->nc; j++)
            r[c->nsub + j - 1] = m->row[i][j];
        out.row[n++] = r;
    }
    out.nr = n;
    return out;
}

static PMat mat_default(Arena *a, const PMat *m) {
    PMat out;
    uint32_t n = 0;

    out.nr = 0;
    out.nc = m->nc - 1;
    out.row = m->nr ? arena_alloc(a, (size_t)m->nr * sizeof *out.row) : NULL;
    out.colty = out.nc ? m->colty + 1 : NULL;
    for (uint32_t i = 0; i < m->nr; i++) {
        const DPat **r;

        if (!pat_ctor_is_default(m->row[i][0]))
            continue;
        if (out.nc) {
            r = arena_alloc(a, (size_t)out.nc * sizeof *r);
            for (uint32_t j = 1; j < m->nc; j++)
                r[j - 1] = m->row[i][j];
        } else {
            r = NULL;
        }
        out.row[n++] = r;
    }
    out.nr = n;
    return out;
}

static PMat mat_strip(Arena *a, const PMat *m) {
    PMat out;
    uint32_t ncols = m->nc - 1;

    out.nr = m->nr;
    out.nc = ncols;
    out.row = m->nr ? arena_alloc(a, (size_t)m->nr * sizeof *out.row) : NULL;
    out.colty = ncols ? m->colty + 1 : NULL;
    for (uint32_t i = 0; i < m->nr; i++) {
        const DPat **r;

        if (ncols) {
            r = arena_alloc(a, (size_t)ncols * sizeof *r);
            for (uint32_t j = 1; j < m->nc; j++)
                r[j - 1] = m->row[i][j];
        } else {
            r = NULL;
        }
        out.row[i] = r;
    }
    return out;
}

/* Heads of the first column, optionally with `extra`. */
static const DPat **heads_with(Arena *a, const PMat *m, const DPat *extra,
                               uint32_t *n) {
    const DPat **h = arena_alloc(a, (size_t)(m->nr + 1) * sizeof *h);

    for (uint32_t i = 0; i < m->nr; i++)
        h[i] = m->row[i][0];
    *n = m->nr;
    if (extra)
        h[(*n)++] = extra;
    return h;
}

static const Type *col_type(const PMat *m) {
    return m->nc ? ty_prune(m->colty[0]) : NULL;
}

/* ------------------------------------------------------------------ */
/* usefulness                                                          */

static bool useful_m(TyCtx *tc, Arena *a, PMat *m, const DPat *const *q,
                     uint32_t depth) {
    expand_or(a, m);

    if (m->nc == 0)
        return m->nr == 0;
    if (depth > PAT_MAX_DEPTH)
        return true;               /* recursive single constructor: be safe */
    while (m->nr > 0 && is_wild(q[0]) && all_head_wild(m)) {
        *m = mat_strip(a, m);
        q++;
        if (m->nc == 0)
            return m->nr == 0;
    }

    if (is_wild(q[0])) {
        const DPat **h;
        uint32_t nh;
        PatCtorSet set;

        h = heads_with(a, m, NULL, &nh);
        set = pat_ctor_split(tc, col_type(m), h, nh);
        for (uint32_t i = 0; i < set.n; i++) {
            PMat s = mat_specialize(a, m, &set.v[i]);
            uint32_t nq = m->nc - 1 + set.v[i].nsub;
            const DPat **q2 = arena_alloc(a, (size_t)nq * sizeof *q2);

            for (uint32_t j = 0; j < set.v[i].nsub; j++)
                q2[j] = mk_wild(a, set.v[i].subty ? set.v[i].subty[j] : NULL);
            for (uint32_t j = 1; j < m->nc; j++)
                q2[set.v[i].nsub + j - 1] = q[j];
            if (useful_m(tc, a, &s, q2, depth + 1))
                return true;
        }
        if (!set.covers) {
            PMat d = mat_default(a, m);

            return useful_m(tc, a, &d, q + 1, depth + 1);
        }
        return false;
    }

    if (q[0]->k == DP_OR) {
        for (uint32_t i = 0; i < q[0]->nsub; i++) {
            const DPat **q2 = arena_alloc(a, (size_t)m->nc * sizeof *q2);

            for (uint32_t j = 0; j < m->nc; j++)
                q2[j] = q[j];
            q2[0] = q[0]->sub[i];
            if (useful_m(tc, a, m, q2, depth + 1))
                return true;
        }
        return false;
    }

    if (q[0]->k == DP_OPAQUE) {
        PMat d = mat_default(a, m);

        return useful_m(tc, a, &d, q + 1, depth + 1);
    }

    {
        const DPat **h;
        uint32_t nh, nq;
        PatCtorSet set;

        h = heads_with(a, m, q[0], &nh);
        set = pat_ctor_split(tc, col_type(m), h, nh);
        for (uint32_t i = 0; i < set.n; i++) {
            PMat s;
            DPat **sub;
            uint32_t nsub;
            const DPat **q2;

            if (!pat_ctor_match(q[0], &set.v[i]))
                continue;
            if (!pat_ctor_specialize(a, q[0], &set.v[i], &sub, &nsub))
                continue;
            s = mat_specialize(a, m, &set.v[i]);
            nq = s.nc;
            q2 = arena_alloc(a, (size_t)nq * sizeof *q2);
            for (uint32_t j = 0; j < nsub; j++)
                q2[j] = sub[j];
            for (uint32_t j = 1; j < m->nc; j++)
                q2[nsub + j - 1] = q[j];
            if (useful_m(tc, a, &s, q2, depth + 1))
                return true;
        }
    }
    return false;
}

bool pat_matrix_useful(TyCtx *tc, const DArm *arms, uint32_t narms,
                       const Type *scrut, const DPat *cand) {
    Arena *a = tyctx_arena(tc);
    PMat m = mat_arms(a, arms, narms, scrut);
    const DPat **q = arena_alloc(a, sizeof *q);

    q[0] = cand ? cand : mk_wild(a, scrut);
    return useful_m(tc, a, &m, q, 0);
}

bool pat_matrix_arm_useful(TyCtx *tc, const DArm *arms, uint32_t narms,
                           const Type *scrut, uint32_t idx) {
    if (idx >= narms)
        return false;
    return pat_matrix_useful(tc, arms, idx, scrut, arms[idx].pat);
}

/* ------------------------------------------------------------------ */
/* exhaustiveness                                                      */

static bool exhaustive_m(TyCtx *tc, Arena *a, PMat *m, uint32_t depth) {
    expand_or(a, m);

    if (m->nc == 0)
        return m->nr > 0;
    if (depth > PAT_MAX_DEPTH)
        return false;              /* recursive single constructor: open */

    while (m->nr > 0 && all_head_wild(m)) {
        *m = mat_strip(a, m);
        if (m->nc == 0)
            return m->nr > 0;
    }

    {
        const DPat **h;
        uint32_t nh;
        PatCtorSet set;

        h = heads_with(a, m, NULL, &nh);
        set = pat_ctor_split(tc, col_type(m), h, nh);
        for (uint32_t i = 0; i < set.n; i++) {
            PMat s = mat_specialize(a, m, &set.v[i]);

            if (!exhaustive_m(tc, a, &s, depth + 1))
                return false;
        }
        if (!set.covers) {
            PMat d = mat_default(a, m);

            return exhaustive_m(tc, a, &d, depth + 1);
        }
        return true;
    }
}

bool pat_matrix_exhaustive(TyCtx *tc, const DArm *arms, uint32_t narms,
                           const Type *scrut) {
    Arena *a = tyctx_arena(tc);
    PMat m = mat_arms(a, arms, narms, scrut);

    return exhaustive_m(tc, a, &m, 0);
}

/* ------------------------------------------------------------------ */
/* witnesses                                                           */

static PatWitness *wit_alloc(Arena *a, DKind k, const Type *ty) {
    PatWitness *w = arena_alloc(a, sizeof *w);

    w->k = k;
    w->ty = ty;
    return w;
}

static PatWitness *wit_wild(Arena *a, const Type *ty) {
    return wit_alloc(a, DP_WILD, ty);
}

static bool wit_add(WitRows *out, const WitRow *r) {
    if (out->n >= PAT_WITNESS_MAX)
        return false;
    out->v[out->n++] = *r;
    return true;
}

/* Replace r->col[0..nsub) by one constructor node; the remaining columns are
   shifted after it. */
static void wit_compose(Arena *a, WitRow *r, const PatCtor *c,
                        const Type *ty) {
    PatWitness *w = wit_alloc(a, DP_WILD, ty);
    uint32_t nsub = c->nsub;
    uint32_t keep = r->n > nsub ? r->n - nsub : 0;
    PatWitness **col;

    switch (c->k) {
    case PC_SINGLE:
        w->k = DP_SINGLE;
        break;
    case PC_VARIANT:
        w->k = DP_VARIANT;
        w->variant = c->variant;
        break;
    case PC_BOOL:
        w->k = DP_BOOL;
        w->value = c->value;
        break;
    case PC_INT:
        w->k = DP_RANGE;
        w->lo = c->lo;
        w->hi = c->hi;
        break;
    }
    w->nsub = nsub;
    w->sub = nsub ? arena_alloc(a, (size_t)nsub * sizeof *w->sub) : NULL;
    for (uint32_t i = 0; i < nsub; i++)
        w->sub[i] = i < r->n ? r->col[i]
                             : wit_wild(a, c->subty ? c->subty[i] : ty);

    col = arena_alloc(a, (size_t)(keep + 1) * sizeof *col);
    col[0] = w;
    for (uint32_t i = 0; i < keep; i++)
        col[1 + i] = r->col[nsub + i];
    r->col = col;
    r->n = keep + 1;
}

static void wit_prepend_wild(Arena *a, WitRow *r, const Type *ty) {
    PatWitness **col = arena_alloc(a, (size_t)(r->n + 1) * sizeof *col);

    col[0] = wit_wild(a, ty);
    for (uint32_t i = 0; i < r->n; i++)
        col[1 + i] = r->col[i];
    r->col = col;
    r->n++;
}

static void witness_m(TyCtx *tc, Arena *a, PMat *m, WitRows *out,
                      uint32_t depth) {


    expand_or(a, m);

    if (depth > PAT_WITNESS_DEPTH) {
        WitRow r;

        r.n = m->nc;
        r.col = r.n ? arena_alloc(a, (size_t)r.n * sizeof *r.col) : NULL;
        for (uint32_t i = 0; i < r.n; i++)
            r.col[i] = wit_wild(a, m->colty[i]);
        wit_add(out, &r);
        return;
    }

    if (m->nc == 0) {
        WitRow r;

        if (m->nr != 0)
            return;
        r.n = 0;
        r.col = NULL;
        wit_add(out, &r);
        return;
    }

    if (m->nr > 0) {
        uint32_t nstrip = 0;

        while (all_head_wild(m)) {
            *m = mat_strip(a, m);
            nstrip++;
            if (m->nc == 0)
                return;             /* a wildcard row covers everything */
        }
        if (nstrip) {
            const Type **tys = arena_alloc(a, (size_t)nstrip * sizeof *tys);
            const Type *const *orig = m->colty - nstrip;
            uint32_t start = out->n;

            for (uint32_t i = 0; i < nstrip; i++)
                tys[i] = orig[i];
            witness_m(tc, a, m, out, depth + 1);
            for (uint32_t i = start; i < out->n; i++)
                for (uint32_t j = nstrip; j > 0; j--)
                    wit_prepend_wild(a, &out->v[i], tys[j - 1]);
            return;
        }
    }

    {
        const DPat **h;
        uint32_t nh;
        PatCtorSet set;

        h = heads_with(a, m, NULL, &nh);
        set = pat_ctor_split(tc, col_type(m), h, nh);

        for (uint32_t i = 0; i < set.n; i++) {
            PMat s = mat_specialize(a, m, &set.v[i]);
            uint32_t start = out->n;

            witness_m(tc, a, &s, out, depth + 1);
            for (uint32_t j = start; j < out->n; j++)
                wit_compose(a, &out->v[j], &set.v[i], m->colty[0]);
            if (out->n >= PAT_WITNESS_MAX)
                return;
        }
        if (!set.covers) {
            PMat d = mat_default(a, m);
            uint32_t start = out->n;

            witness_m(tc, a, &d, out, depth + 1);
            for (uint32_t j = start; j < out->n; j++)
                wit_prepend_wild(a, &out->v[j], m->colty[0]);
        }
    }
}

uint32_t pat_matrix_witness(TyCtx *tc, const DArm *arms, uint32_t narms,
                            const Type *scrut, PatWitness ***out) {
    Arena *a = tyctx_arena(tc);
    PMat m = mat_arms(a, arms, narms, scrut);
    WitRows rows;

    rows.n = 0;
    witness_m(tc, a, &m, &rows, 0);
    *out = rows.n ? arena_alloc(a, (size_t)rows.n * sizeof **out) : NULL;
    for (uint32_t i = 0; i < rows.n; i++)
        (*out)[i] = rows.v[i].n ? rows.v[i].col[0] : wit_wild(a, scrut);
    return rows.n;
}

/* ------------------------------------------------------------------ */
/* witness text                                                        */

static char *astr(Arena *a, const char *fmt, ...) {
    char tmp[256];
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    if (n < 0)
        return arena_strndup(a, "", 0);
    if ((size_t)n < sizeof tmp)
        return arena_strndup(a, tmp, (size_t)n);

    {
        char *s = arena_alloc(a, (size_t)n + 1);

        va_start(ap, fmt);
        vsnprintf(s, (size_t)n + 1, fmt, ap);
        va_end(ap);
        return s;
    }
}

static char *str_join(Arena *a, char *const *part, uint32_t n,
                      const char *sep) {
    size_t len = 0, sl = strlen(sep);
    char *s;

    for (uint32_t i = 0; i < n; i++)
        len += strlen(part[i]);
    len += n > 0 ? (size_t)(n - 1) * sl : 0;
    s = arena_alloc(a, len + 1);
    len = 0;
    for (uint32_t i = 0; i < n; i++) {
        size_t l = strlen(part[i]);

        memcpy(s + len, part[i], l);
        len += l;
        if (i + 1 < n) {
            memcpy(s + len, sep, sl);
            len += sl;
        }
    }
    s[len] = '\0';
    return s;
}

static const char *sync_str(const TyCtx *tc, Sym s) {
    const char *p = tyctx_sym_str(tc, s);

    return p && *p ? p : "?";
}

static char *range_str(Arena *a, const PatWitness *w) {
    const Type *t = w->ty;
    const char *tn = "int";
    bool sig = false;

    if (t && t->kind == TY_PRIM) {
        tn = prim_name((PrimKind)t->prim);
        sig = prim_is_signed((PrimKind)t->prim);
    }
    if (sig) {
        int64_t lo = (int64_t)(w->lo ^ (1ULL << 63));
        int64_t hi = (int64_t)(w->hi ^ (1ULL << 63));

        return astr(a, "%s %lld..=%lld", tn, (long long)lo, (long long)hi);
    }
    return astr(a, "%s %llu..=%llu", tn, (unsigned long long)w->lo,
                (unsigned long long)w->hi);
}

static char *wit_text(TyCtx *tc, Arena *a, const PatWitness *w, bool top) {
    if (!w || w->k == DP_WILD)
        return arena_strndup(a, top ? "default" : "_", strlen(top ? "default" : "_"));
    if (w->k == DP_BOOL)
        return arena_strndup(a, w->value ? "true" : "false",
                             w->value ? 4 : 5);
    if (w->k == DP_RANGE)
        return range_str(a, w);

    if (w->k == DP_VARIANT) {
        const TyHost *h = tyctx_host(tc);
        const char *tn = "?";
        const char *vn = "?";
        char *name;

        if (h && h->name && w->ty && w->ty->kind == TY_ADT)
            tn = sync_str(tc, h->name(h->self, w->ty->decl));
        if (h && h->variant_name && w->ty && w->ty->kind == TY_ADT)
            vn = sync_str(tc, h->variant_name(h->self, w->ty->decl, w->variant));
        name = astr(a, "%s.%s", tn, vn);
        if (w->nsub == 0)
            return name;
        {
            char **part = arena_alloc(a, (size_t)w->nsub * sizeof *part);
            char *inside;

            for (uint32_t i = 0; i < w->nsub; i++)
                part[i] = wit_text(tc, a, w->sub[i], false);
            inside = str_join(a, part, w->nsub, ", ");
            return astr(a, "%s(%s)", name, inside);
        }
    }

    if (w->k == DP_SINGLE) {
        if (w->ty && w->ty->kind == TY_TUPLE) {
            char **part = arena_alloc(a, (size_t)w->nsub * sizeof *part);
            char *inside;

            for (uint32_t i = 0; i < w->nsub; i++)
                part[i] = wit_text(tc, a, w->sub[i], false);
            inside = str_join(a, part, w->nsub, ", ");
            return astr(a, "(%s)", inside);
        }
        if (w->ty && w->ty->kind == TY_ADT) {
            const TyHost *h = tyctx_host(tc);
            char **part = arena_alloc(a, (size_t)w->nsub * sizeof *part);

            for (uint32_t i = 0; i < w->nsub; i++) {
                const char *fn = "?";
                char *val = wit_text(tc, a, w->sub[i], false);

                if (h && h->field_name && w->ty->decl)
                    fn = sync_str(tc, h->field_name(h->self, w->ty->decl, i));
                part[i] = astr(a, "%s: %s", fn, val);
            }
            return astr(a, "{ %s }", str_join(a, part, w->nsub, ", "));
        }
        if (w->nsub == 1 && w->sub)
            return wit_text(tc, a, w->sub[0], false);
    }
    return arena_strndup(a, "_", 1);
}

const char *pat_witness_str(TyCtx *tc, const PatWitness *w) {
    return wit_text(tc, tyctx_arena(tc), w, true);
}

uint32_t pat_matrix_missing(TyCtx *tc, const DArm *arms, uint32_t narms,
                            const Type *scrut, const char ***out) {
    PatWitness **w;
    uint32_t n = pat_matrix_witness(tc, arms, narms, scrut, &w);
    Arena *a = tyctx_arena(tc);
    const char **s = n ? arena_alloc(a, (size_t)n * sizeof *s) : NULL;

    for (uint32_t i = 0; i < n; i++)
        s[i] = wit_text(tc, a, w[i], true);
    *out = s;
    return n;
}
