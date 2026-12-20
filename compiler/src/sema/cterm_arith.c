#include "sema/types.h"

#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "hash.h"
#include "map.h"
#include "strbuf.h"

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

/* A06: an opaque neutral node (`/` or `%`, or a `+ - *` whose operands have
   no recorded polynomial) keeps its operands so the written normal form can
   be rendered.  A27 continues to store polynomials for folding. */
typedef struct OpNF {
    CtOp op;
    const ConstTerm *a, *b;
} OpNF;

#define TAG_VAL   0x51a7e1d3u
#define TAG_PARAM 0x2c93b7f5u
#define TAG_POLY  0x7be4c16du
#define TAG_OP    0x93d5a28fu
#define TAG_VAR   0xc1a3e579u

/* ---- per-TyCtx registry: nf_hash -> Poly and nf_hash -> OpNF ---- */

/* The registry has one row per TyCtx that has ever folded a neutral node and
   grows to fit: a process may type-check more than one compilation, and the
   old fixed eight rows silently replaced row 0 on the ninth, discarding that
   context's normal forms (its neutrals then rendered as `#hash`).  Rows are
   never recycled, so a live TyCtx's row is never shared with another one. */

typedef struct Reg { TyCtx *tc; Map *poly; Map *ops; } Reg;

static Reg *g_reg;
static size_t g_nreg, g_capreg;
static bool g_atexit;

static void reg_dispose(void) {
    for (size_t i = 0; i < g_nreg; i++) {
        if (g_reg[i].poly)
            map_free(g_reg[i].poly);
        if (g_reg[i].ops)
            map_free(g_reg[i].ops);
    }
    free(g_reg);
    g_reg = NULL;
    g_nreg = g_capreg = 0;
}

static void reg_reserve(size_t want) {
    size_t cap;

    if (want <= g_capreg)
        return;
    cap = g_capreg ? g_capreg : 8;
    while (cap < want)
        cap *= 2;
    g_reg = xrealloc(g_reg, cap * sizeof *g_reg);
    memset(g_reg + g_capreg, 0, (cap - g_capreg) * sizeof *g_reg);
    g_capreg = cap;
}

static uint64_t reg_hash(const void *k) {
    return hash_u64((uint64_t)(uintptr_t)k);
}

static bool reg_eq(const void *a, const void *b) { return a == b; }

static Reg *reg_entry(TyCtx *tc) {
    Reg *r;

    for (size_t i = 0; i < g_nreg; i++)
        if (g_reg[i].tc == tc)
            return &g_reg[i];
    if (!g_atexit) {
        atexit(reg_dispose);
        g_atexit = true;
    }
    reg_reserve(g_nreg + 1);
    r = &g_reg[g_nreg++];
    r->tc = tc;
    r->poly = map_new(reg_hash, reg_eq);
    r->ops = map_new(reg_hash, reg_eq);
    return r;
}

static Reg *reg_lookup(TyCtx *tc) {
    for (size_t i = 0; i < g_nreg; i++)
        if (g_reg[i].tc == tc)
            return &g_reg[i];
    return NULL;
}

static Poly *reg_find(TyCtx *tc, uint64_t h) {
    return map_get(reg_entry(tc)->poly, MAP_KEY(h));
}

static void reg_put(TyCtx *tc, uint64_t h, const Poly *p) {
    Poly *slot = arena_alloc(tyctx_arena(tc), sizeof *slot);

    *slot = *p;
    map_put(reg_entry(tc)->poly, MAP_KEY(h), slot);
}

static const Poly *reg_poly_lookup(TyCtx *tc, uint64_t h) {
    Reg *r = reg_lookup(tc);
    return r ? map_get(r->poly, MAP_KEY(h)) : NULL;
}

static void reg_op_put(TyCtx *tc, uint64_t h, const OpNF *o) {
    OpNF *slot = arena_alloc(tyctx_arena(tc), sizeof *slot);

    *slot = *o;
    map_put(reg_entry(tc)->ops, MAP_KEY(h), slot);
}

static const OpNF *reg_op_lookup(TyCtx *tc, uint64_t h) {
    Reg *r = reg_lookup(tc);
    return r ? map_get(r->ops, MAP_KEY(h)) : NULL;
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
    if (t->k == CONST_VAR)
        return false;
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
    if (t->k == CONST_VAR) {
        uint64_t h = hash_u64(TAG_VAR);

        return hash_combine(h, hash_u64(t->val));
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
    OpNF o;

    h = hash_combine(h, hash_u64((uint64_t)op));
    if (commutative && hb < ha) {
        const ConstTerm *t = a;
        uint64_t th = ha;

        a = b;
        b = t;
        ha = hb;
        hb = th;
    }
    h = hash_combine(h, ha);
    h = hash_combine(h, hb);
    o.op = op;
    o.a = a;
    o.b = b;
    reg_op_put(tc, h, &o);
    return cterm_neutral(tc, h);
}

/* ---- A06: written normal forms for printing ---- */

static const char *param_spelling(TyCtx *tc, const void *decl, uint32_t idx) {
    return tyctx_param_name(tc, decl, idx);
}

static void render_term(Sb *b, TyCtx *tc, const ConstTerm *t);
static void render_op(Sb *b, TyCtx *tc, const OpNF *o);

static bool composite(const TyCtx *tc, const ConstTerm *t) {
    const Poly *p;
    TyCtx *m = (TyCtx *)tc;

    if (t->k != CONST_NEUTRAL)
        return false;
    if (reg_op_lookup(m, t->nf_hash))
        return true;
    p = reg_poly_lookup(m, t->nf_hash);
    return p && p->nm + (p->c != 0 ? 1u : 0u) > 1;
}

static void render_poly(Sb *b, TyCtx *tc, const Poly *p) {
    bool any = false;

    for (uint32_t i = 0; i < p->nm; i++) {
        const Mono *m = &p->m[i];
        bool neg = m->coef < 0;
        uint64_t mag = neg ? (uint64_t)0 - (uint64_t)m->coef : (uint64_t)m->coef;

        if (any)
            sb_puts(b, neg ? "-" : "+");
        else if (neg)
            sb_putc(b, '-');
        if (!(mag == 1 && m->np > 0)) {
            sb_printf(b, "%llu", (unsigned long long)mag);
            if (m->np)
                sb_putc(b, '*');
        }
        for (uint32_t j = 0; j < m->np; j++) {
            if (j)
                sb_putc(b, '*');
            sb_puts(b, param_spelling(tc, m->ps[j].decl, m->ps[j].idx));
        }
        any = true;
    }
    if (p->c != 0 || !any) {
        bool neg = p->c < 0;
        uint64_t mag = neg ? (uint64_t)0 - (uint64_t)p->c : (uint64_t)p->c;

        if (any)
            sb_puts(b, neg ? "-" : "+");
        else if (neg)
            sb_putc(b, '-');
        sb_printf(b, "%llu", (unsigned long long)mag);
    }
}

static void render_operand(Sb *b, TyCtx *tc, const ConstTerm *t) {
    bool par = composite(tc, t);

    if (par)
        sb_putc(b, '(');
    render_term(b, tc, t);
    if (par)
        sb_putc(b, ')');
}

static void render_op(Sb *b, TyCtx *tc, const OpNF *o) {
    static const char *const sym[] = { "+", "-", "*", "/", "%" };

    render_operand(b, tc, o->a);
    sb_puts(b, sym[o->op]);
    render_operand(b, tc, o->b);
}

static void render_term(Sb *b, TyCtx *tc, const ConstTerm *t) {
    const Poly *p;
    const OpNF *o;

    switch (t->k) {
    case CONST_VAL:
        sb_printf(b, "%lld", (long long)val_of(t->val));
        break;
    case CONST_PARAM:
        sb_puts(b, param_spelling(tc, t->decl, t->idx));
        break;
    case CONST_NEUTRAL:
        p = reg_poly_lookup(tc, t->nf_hash);
        o = reg_op_lookup(tc, t->nf_hash);
        if (p)
            render_poly(b, tc, p);
        else if (o)
            render_op(b, tc, o);
        else
            sb_printf(b, "#%llx", (unsigned long long)t->nf_hash);
        break;
    case CONST_VAR:
        sb_printf(b, "_%llu", (unsigned long long)t->val);
        break;
    }
}

const char *cterm_neutral_str(const TyCtx *tc, const ConstTerm *t) {
    TyCtx *m = (TyCtx *)tc;
    const Poly *p;
    const OpNF *o;
    Sb b;
    char *out;
    size_t n;

    if (!tc || !t || t->k != CONST_NEUTRAL)
        return NULL;
    p = reg_poly_lookup(m, t->nf_hash);
    o = reg_op_lookup(m, t->nf_hash);
    if (!p && !o)
        return NULL;
    sb_init(&b);
    if (p)
        render_poly(&b, m, p);
    else
        render_op(&b, m, o);
    n = sb_len(&b);
    out = arena_alloc(tyctx_arena(tc), n + 1);
    memcpy(out, sb_str(&b), n + 1);
    sb_free(&b);
    return out;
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


/* ---- substitution through const expressions (Q205) ---- */

typedef struct IdxLookup { const ConstTerm *const *cs; uint32_t n; } IdxLookup;

static const ConstTerm *lookup_idx(void *ctx, const void *decl, uint32_t idx) {
    IdxLookup *l = ctx;

    (void)decl;
    if (!l || idx >= l->n)
        return NULL;
    return l->cs[idx];
}

static const ConstTerm *subst_rec(TyCtx *tc, const ConstTerm *t, CtLookup fn, void *ctx,
                                  bool *changed, int depth) {
    const OpNF *o;
    const Poly *p;

    if (!t || depth > 64)
        return t;
    t = cterm_prune(tc, t);
    if (!t)
        return NULL;
    if (t->k == CONST_VAL || t->k == CONST_VAR)
        return t;
    if (t->k == CONST_PARAM) {
        const ConstTerm *r = fn ? fn(ctx, t->decl, t->idx) : NULL;

        if (!r) {
            /* A param whose index is outside the array is still the same
               written parameter in a non-const position. */
            return t;
        }
        r = cterm_prune(tc, r);
        if (r != t && changed)
            *changed = true;
        return r;
    }
    o = reg_op_lookup(tc, t->nf_hash);
    if (o) {
        bool ca = false, cb = false;
        const ConstTerm *a = subst_rec(tc, o->a, fn, ctx, &ca, depth + 1);
        const ConstTerm *b = subst_rec(tc, o->b, fn, ctx, &cb, depth + 1);
        unsigned err = 0;
        const ConstTerm *r;

        if (!ca && !cb)
            return t;
        r = cterm_arith(tc, o->op, a, b, &err);
        if (changed)
            *changed = true;
        return err ? t : r;
    }
    p = reg_poly_lookup(tc, t->nf_hash);
    if (p) {
        bool any = false;
        const ConstTerm *acc = cterm_val(tc, bits_of(p->c));

        for (uint32_t i = 0; i < p->nm; i++) {
            const Mono *m = &p->m[i];
            const ConstTerm *term = cterm_val(tc, bits_of(m->coef));

            for (uint32_t j = 0; j < m->np; j++) {
                const ConstTerm *v = subst_rec(tc,
                    cterm_param(tc, m->ps[j].decl, m->ps[j].idx), fn, ctx, &any, depth + 1);
                unsigned err = 0;

                term = cterm_arith(tc, CTO_MUL, term, v, &err);
                if (err || !term)
                    return t;
            }
            acc = cterm_arith(tc, CTO_ADD, acc, term, &(unsigned){ 0 });
            if (!acc)
                return t;
        }
        if (!any)
            return t;
        if (changed)
            *changed = true;
        return acc;
    }
    return t;
}

const ConstTerm *cterm_subst(TyCtx *tc, const ConstTerm *t, CtLookup fn, void *ctx) {
    bool changed = false;
    const ConstTerm *r;

    if (!tc || !t)
        return t;
    r = subst_rec(tc, t, fn, ctx, &changed, 0);
    if (!changed && r == t)
        return t;
    return r ? cterm_prune(tc, r) : t;
}

const ConstTerm *cterm_subst_idx(TyCtx *tc, const ConstTerm *t,
                                 const ConstTerm *const *consts, uint32_t n) {
    IdxLookup l;

    l.cs = consts;
    l.n = n;
    if (!tc || !t || !consts || !n)
        return t;
    return cterm_subst(tc, t, lookup_idx, &l);
}
