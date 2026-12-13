#include "harness.h"

#include <stdint.h>
#include <string.h>

#include "sema/pat.h"
#include "sema/pat_int.h"
#include "sema/tyintern.h"
#include "sema/types.h"

/* M3a A24: usefulness, exhaustiveness and witness text for the pattern engine
 * (pat_matrix.c) and the report policy over it (pat_report.c).
 *
 * Patterns are built by hand; a fake TyHost answers variant names, field
 * counts and payload types from a descriptor table, substituting TY_PARAM
 * payloads from the ADT's type arguments so Option(T) works generically.
 * Every type is an enum except the tuple and primitive scrutinees, so
 * constructor splitting exercises variant sets, bool and integer intervals. */

typedef struct Variant {
    const Type *f[4];
    uint32_t n;
    Sym name;
} Variant;

typedef struct Decl {
    uint32_t flags;
    Sym name;
    Variant v[8];
    uint32_t nv;
} Decl;

typedef struct Host {
    Decl *ds[16];
    uint32_t nd;
} Host;

static Decl g_decls[16];
static uint32_t g_nd;
static Host g_host;
static TyCtx *g_tc;
static Interner *g_in;
static Arena *g_a;

static Decl *mk(uint32_t flags, const char *name) {
    Decl *d = &g_decls[g_nd++];

    memset(d, 0, sizeof *d);
    d->flags = flags;
    d->name = intern(g_in, name, strlen(name));
    g_host.ds[g_host.nd++] = d;
    return d;
}

static Variant *add_variant(Decl *d, const char *name) {
    Variant *v = &d->v[d->nv++];

    memset(v, 0, sizeof *v);
    v->name = intern(g_in, name, strlen(name));
    return v;
}

static Decl *decl_of(const void *p) {
    for (uint32_t i = 0; i < g_host.nd; i++)
        if (g_host.ds[i] == p)
            return g_host.ds[i];
    return NULL;
}

static const Type *subst(const Type *f, const Type *adt) {
    if (f && f->kind == TY_PARAM && adt && adt->kids && f->idx < adt->n)
        return adt->kids[f->idx];
    return f;
}

static uint32_t host_flags(void *self, const void *decl, const void *from_unit) {
    Decl *d = decl_of(decl);

    (void)self;
    (void)from_unit;
    return d ? d->flags : 0;
}

static Sym host_name(void *self, const void *decl) {
    Decl *d = decl_of(decl);

    (void)self;
    return d ? d->name : 0;
}

static uint32_t host_nvariants(void *self, const void *decl) {
    Decl *d = decl_of(decl);

    (void)self;
    return d ? d->nv : 0;
}

static Sym host_variant_name(void *self, const void *decl, uint32_t v) {
    Decl *d = decl_of(decl);

    (void)self;
    if (!d || v >= d->nv)
        return 0;
    return d->v[v].name;
}

/* A `void` payload is erased: the variant carries no sub-pattern. */
static uint32_t host_variant_nfields(void *self, const Type *adt, uint32_t v) {
    Decl *d = decl_of(adt->decl);
    const Type *f;

    (void)self;
    if (!d || v >= d->nv)
        return 0;
    if (d->v[v].n == 1) {
        f = d->v[v].f[0];
        if (f && f->kind == TY_PRIM && f->prim == P_VOID)
            return 0;
    }
    return d->v[v].n;
}

static const Type *host_variant_field(void *self, const Type *adt, uint32_t v, uint32_t i) {
    Decl *d = decl_of(adt->decl);

    (void)self;
    if (!d || v >= d->nv || i >= d->v[v].n)
        return NULL;
    return subst(d->v[v].f[i], adt);
}

static const TyHost g_tyhost = {
    .self = &g_host,
    .flags = host_flags,
    .name = host_name,
    .nvariants = host_nvariants,
    .variant_name = host_variant_name,
    .variant_nfields = host_variant_nfields,
    .variant_field = host_variant_field,
};

/* ------------------------------------------------------------------ */
/* pattern builders                                                    */

static DPat *pwild(const Type *t) {
    DPat *p = arena_alloc(g_a, sizeof *p);

    p->k = DP_WILD;
    p->ty = t;
    return p;
}

static DPat *pbool(const Type *t, bool v) {
    DPat *p = pwild(t);

    p->k = DP_BOOL;
    p->variant = v ? 1 : 0;
    return p;
}

static DPat *prange(const Type *t, uint64_t lo, uint64_t hi) {
    DPat *p = pwild(t);

    p->k = DP_RANGE;
    p->lo = lo;
    p->hi = hi;
    return p;
}

static DPat *psub(DKind k, const Type *t, DPat **sub, uint32_t n) {
    DPat *p = pwild(t);

    p->k = k;
    p->nsub = n;
    if (n) {
        p->sub = arena_alloc(g_a, (size_t)n * sizeof *p->sub);
        for (uint32_t i = 0; i < n; i++)
            p->sub[i] = sub[i];
    }
    return p;
}

static DPat *pvariant(const Type *t, uint32_t v, DPat **sub, uint32_t n) {
    DPat *p = psub(DP_VARIANT, t, sub, n);

    p->variant = v;
    return p;
}

static DPat *psingle(const Type *t, DPat **sub, uint32_t n) {
    return psub(DP_SINGLE, t, sub, n);
}

static DPat *por(const Type *t, DPat **sub, uint32_t n) {
    return psub(DP_OR, t, sub, n);
}

static DArm A(DPat *p) {
    DArm a;

    memset(&a, 0, sizeof a);
    a.pat = p;
    return a;
}

static DArm AG(DPat *p) {
    DArm a = A(p);

    a.guarded = true;
    return a;
}

static DArm ADEF(void) {
    DArm a;

    memset(&a, 0, sizeof a);
    a.is_default = true;
    return a;
}

#define NARM(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))

/* ------------------------------------------------------------------ */
/* expectations                                                        */

static void expect_useful(const char *what, const DArm *arms, uint32_t n,
                          const Type *scrut, const DPat *cand, bool want) {
    bool got = pat_matrix_useful(g_tc, arms, n, scrut, cand);

    if (got != want) {
        fprintf(stderr, "useful %s: got %d want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
}

static void expect_arm_useful(const char *what, const DArm *arms, uint32_t n,
                              const Type *scrut, uint32_t idx, bool want) {
    bool got = pat_matrix_arm_useful(g_tc, arms, n, scrut, idx);

    if (got != want) {
        fprintf(stderr, "arm_useful %s: got %d want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
}

static void expect_exhaustive(const char *what, const DArm *arms, uint32_t n,
                              const Type *scrut, bool want) {
    bool got = pat_matrix_exhaustive(g_tc, arms, n, scrut);

    if (got != want) {
        fprintf(stderr, "exhaustive %s: got %d want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
}

/* One call to pat_analyze, checking every field the report layer fills. */
static void expect_analysis(const char *what, const DArm *arms, uint32_t n,
                            const Type *scrut, bool exh, bool redundant, bool nonexh,
                            const char *const *miss, uint32_t nmiss,
                            const uint32_t *un, uint32_t nun) {
    PatResult r = pat_analyze(g_tc, g_in, NULL, arms, n, scrut);

    if (r.exhaustive != exh) {
        fprintf(stderr, "analyze %s: exhaustive got %d want %d\n", what,
                (int)r.exhaustive, (int)exh);
        sc_fails++;
    }
    if (r.default_redundant != redundant) {
        fprintf(stderr, "analyze %s: redundant got %d want %d\n", what,
                (int)r.default_redundant, (int)redundant);
        sc_fails++;
    }
    if (r.nonexh_needs_default != nonexh) {
        fprintf(stderr, "analyze %s: nonexh got %d want %d\n", what,
                (int)r.nonexh_needs_default, (int)nonexh);
        sc_fails++;
    }
    if (r.nmissing != nmiss) {
        fprintf(stderr, "analyze %s: nmissing got %u want %u\n", what,
                r.nmissing, nmiss);
        sc_fails++;
    } else {
        for (uint32_t i = 0; i < nmiss; i++)
            if (!r.missing || !r.missing[i] || strcmp(r.missing[i], miss[i]) != 0) {
                fprintf(stderr, "analyze %s: missing[%u] got \"%s\" want \"%s\"\n",
                        what, i, r.missing && r.missing[i] ? r.missing[i] : "(null)",
                        miss[i]);
                sc_fails++;
            }
    }
    if (r.nunreachable != nun) {
        fprintf(stderr, "analyze %s: nunreachable got %u want %u\n", what,
                r.nunreachable, nun);
        sc_fails++;
    } else {
        for (uint32_t i = 0; i < nun; i++)
            if (!r.unreachable || r.unreachable[i] != un[i]) {
                fprintf(stderr, "analyze %s: unreachable[%u] got %u want %u\n", what,
                        i, r.unreachable ? r.unreachable[i] : ~0u, un[i]);
                sc_fails++;
            }
    }
}

/* ------------------------------------------------------------------ */
/* declarations                                                        */

static Decl *d_shape, *d_option, *d_e, *d_foreign;

static void build_decls(void) {
    TyCtx *tc = g_tc;
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *u32 = ty_prim(tc, P_U32);
    const Type *f32 = ty_prim(tc, P_F32);
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *v = ty_prim(tc, P_VOID);
    Variant *va;

    d_shape = mk(ADF_ENUM, "Shape");
    va = add_variant(d_shape, "Rect");
    va->f[va->n++] = u8;
    va->f[va->n++] = u8;
    va = add_variant(d_shape, "Circle");
    va->f[va->n++] = f32;
    (void)u32;

    d_option = mk(ADF_ENUM, "Option");
    add_variant(d_option, "None");
    va = add_variant(d_option, "Some");
    va->f[va->n++] = ty_param(tc, d_option, 0);

    d_e = mk(ADF_ENUM, "E");
    va = add_variant(d_e, "Unit");
    va->f[va->n++] = v;
    va = add_variant(d_e, "Value");
    va->f[va->n++] = b;

    d_foreign = mk(ADF_ENUM | ADF_NONEXH_OUTSIDE, "Foreign");
    add_variant(d_foreign, "A");
    add_variant(d_foreign, "B");
}

/* ------------------------------------------------------------------ */
/* bool                                                                */

static void test_bool(void) {
    TyCtx *tc = g_tc;
    const Type *b = ty_prim(tc, P_BOOL);
    DPat *t = pbool(b, true), *f = pbool(b, false), *w = pwild(b);
    DArm ex[] = { A(f), A(t) };
    DArm one[] = { A(f) };
    DArm dflt[] = { A(f), ADEF() };
    DArm redun[] = { A(f), A(t), ADEF() };
    DArm uw[] = { A(f), A(w) };
    DArm guard[] = { AG(f), AG(t) };
    DArm gdef[] = { AG(w), A(t) };
    DArm gthen[] = { AG(f), A(f) };

    expect_exhaustive("bool both", ex, NARM(ex), b, true);
    expect_exhaustive("bool false", one, NARM(one), b, false);

    expect_analysis("bool both", ex, NARM(ex), b, true, false, false, NULL, 0, NULL, 0);
    expect_analysis("bool false", one, NARM(one), b, false, false, false,
                    (const char *const[]){ "true" }, 1, NULL, 0);
    expect_analysis("bool default", dflt, NARM(dflt), b, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("bool redundant default", redun, NARM(redun), b, true, true,
                    false, NULL, 0, NULL, 0);
    expect_analysis("bool underscore", uw, NARM(uw), b, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("bool guards only", guard, NARM(guard), b, false, false, false,
                    (const char *const[]){ "false", "true" }, 2, NULL, 0);
    expect_analysis("bool guarded default", gdef, NARM(gdef), b, false, false, false,
                    (const char *const[]){ "false" }, 1, NULL, 0);
    expect_analysis("bool guarded then arm", gthen, NARM(gthen), b, false, false,
                    false, (const char *const[]){ "true" }, 1, NULL, 0);

    /* usefulness */
    expect_useful("wild vs empty", (const DArm *)NULL, 0, b, w, true);
    expect_useful("false vs false", one, NARM(one), b, f, false);
    expect_useful("true vs false", one, NARM(one), b, t, true);
    expect_useful("wild vs one", one, NARM(one), b, w, true);
    expect_useful("wild vs both", ex, NARM(ex), b, w, false);
    expect_arm_useful("false after false", one, NARM(one), b, 0, true);
    expect_arm_useful("guarded does not cover", gthen, NARM(gthen), b, 1, true);
    expect_arm_useful("redundant default", redun, NARM(redun), b, 2, false);
}

/* ------------------------------------------------------------------ */
/* enum with payload                                                   */

static void test_enum_payload(void) {
    TyCtx *tc = g_tc;
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *f32 = ty_prim(tc, P_F32);
    const Type *shape = ty_adt(tc, d_shape, NULL, 0, NULL, 0, NULL, 0);
    DPat *rs[2] = { pwild(u8), pwild(u8) };
    DPat *rect = pvariant(shape, 0, rs, 2);
    DPat *cs[1] = { pwild(f32) };
    DPat *circle = pvariant(shape, 1, cs, 1);
    DArm both[] = { A(rect), A(circle) };
    DArm rect_only[] = { A(rect) };
    DArm circle_only[] = { A(circle) };

    expect_analysis("shape both", both, NARM(both), shape, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("shape rect only", rect_only, NARM(rect_only), shape, false,
                    false, false,
                    (const char *const[]){ "Shape.Circle(_)" }, 1, NULL, 0);
    expect_analysis("shape circle only", circle_only, NARM(circle_only), shape,
                    false, false, false,
                    (const char *const[]){ "Shape.Rect(u8 0..=255, u8 0..=255)" },
                    1, NULL, 0);

    /* a wildcard arm makes the payload irrelevant */
    expect_analysis("shape wildcard", (DArm[]){ A(pwild(shape)) }, 1, shape, true,
                    false, false, NULL, 0, NULL, 0);
}

/* ------------------------------------------------------------------ */
/* nested patterns                                                     */

static void test_nested(void) {
    TyCtx *tc = g_tc;
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *optb = ty_adt(tc, d_option, (const Type *[]){ b }, 1, NULL, 0, NULL, 0);
    const Type *optopt = ty_adt(tc, d_option, (const Type *[]){ optb }, 1, NULL, 0, NULL, 0);
    DPat *none = pvariant(optb, 0, NULL, 0);
    DPat *some_f = pvariant(optb, 1, (DPat *[]){ pbool(b, false) }, 1);
    DPat *some_t = pvariant(optb, 1, (DPat *[]){ pbool(b, true) }, 1);
    DArm full[] = { A(none), A(some_f), A(some_t) };
    DArm no_t[] = { A(none), A(some_f) };

    DPat *nnone = pvariant(optopt, 0, NULL, 0);
    DPat *nsome_none = pvariant(optopt, 1, (DPat *[]){ none }, 1);
    DPat *nsome_f = pvariant(optopt, 1, (DPat *[]){ some_f }, 1);
    DPat *nsome_t = pvariant(optopt, 1, (DPat *[]){ some_t }, 1);
    DArm nfull[] = { A(nnone), A(nsome_none), A(nsome_f), A(nsome_t) };
    DArm nno_t[] = { A(nnone), A(nsome_none), A(nsome_f) };
    DArm nonly_some[] = { A(nsome_f) };

    expect_analysis("Option(bool) full", full, NARM(full), optb, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("Option(bool) missing true", no_t, NARM(no_t), optb, false,
                    false, false,
                    (const char *const[]){ "Option.Some(true)" }, 1, NULL, 0);
    expect_analysis("Option(Option(bool)) full", nfull, NARM(nfull), optopt, true,
                    false, false, NULL, 0, NULL, 0);
    expect_analysis("Option(Option(bool)) missing true", nno_t, NARM(nno_t), optopt,
                    false, false, false,
                    (const char *const[]){ "Option.Some(Option.Some(true))" }, 1,
                    NULL, 0);
    expect_analysis("Option(Option(bool)) three missing", nonly_some,
                    NARM(nonly_some), optopt, false, false, false,
                    (const char *const[]){ "Option.None",
                                           "Option.Some(Option.None)",
                                           "Option.Some(Option.Some(true))" },
                    3, NULL, 0);
}

/* ------------------------------------------------------------------ */
/* tuples                                                              */

static void test_tuple(void) {
    TyCtx *tc = g_tc;
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *tt = ty_tuple(tc, (const Type *[]){ b, b }, 2);
    DPat *tw = psingle(tt, (DPat *[]){ pbool(b, true), pwild(b) }, 2);
    DPat *ft = psingle(tt, (DPat *[]){ pbool(b, false), pbool(b, true) }, 2);
    DPat *ff = psingle(tt, (DPat *[]){ pbool(b, false), pbool(b, false) }, 2);
    DArm full[] = { A(tw), A(ft), A(ff) };
    DArm no_ff[] = { A(tw), A(ft) };
    DArm only_tw[] = { A(tw) };

    expect_analysis("(bool,bool) full", full, NARM(full), tt, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("(bool,bool) missing ff", no_ff, NARM(no_ff), tt, false, false,
                    false, (const char *const[]){ "(false, false)" }, 1, NULL, 0);
    expect_analysis("(bool,bool) only tw", only_tw, NARM(only_tw), tt, false, false,
                    false,
                    (const char *const[]){ "(false, false)", "(false, true)" }, 2,
                    NULL, 0);

    /* a tuple always has its single constructor */
    expect_useful("tuple cand", (const DArm *)NULL, 0, tt, tw, true);
}

/* ------------------------------------------------------------------ */
/* integer ranges                                                      */

static void test_ranges(void) {
    TyCtx *tc = g_tc;
    const Type *u8 = ty_prim(tc, P_U8);
    DPat *lo = prange(u8, pat_bias(u8, false, 0), pat_bias(u8, false, 127));
    DPat *hi = prange(u8, pat_bias(u8, false, 128), pat_bias(u8, false, 255));
    DPat *low9 = prange(u8, pat_bias(u8, false, 0), pat_bias(u8, false, 9));
    DPat *high = prange(u8, pat_bias(u8, false, 20), pat_bias(u8, false, 255));
    DPat *mid = prange(u8, pat_bias(u8, false, 10), pat_bias(u8, false, 19));
    DPat *all = prange(u8, pat_bias(u8, false, 0), pat_bias(u8, false, 255));
    DPat *narrow = prange(u8, pat_bias(u8, false, 10), pat_bias(u8, false, 20));
    DArm two[] = { A(lo), A(hi) };
    DArm low_only[] = { A(low9) };
    DArm gap[] = { A(low9), A(high) };
    DArm overlap[] = { A(all), A(narrow) };
    DPat *ors[2] = { low9, high };
    DArm or_cover[] = { A(por(u8, ors, 2)), A(mid) };

    expect_exhaustive("u8 two ranges", two, NARM(two), u8, true);
    expect_analysis("u8 two ranges", two, NARM(two), u8, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("u8 low only", low_only, NARM(low_only), u8, false, false, false,
                    (const char *const[]){ "u8 10..=255" }, 1, NULL, 0);
    expect_analysis("u8 gap", gap, NARM(gap), u8, false, false, false,
                    (const char *const[]){ "u8 10..=19" }, 1, NULL, 0);
    expect_analysis("u8 or cover", or_cover, NARM(or_cover), u8, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("u8 overlap", overlap, NARM(overlap), u8, true, false, false,
                    NULL, 0, (const uint32_t[]){ 1 }, 1);

    expect_useful("u8 covered cand", two, NARM(two), u8, all, false);
    expect_useful("u8 missing cand", low_only, NARM(low_only), u8, mid, true);
}

/* ------------------------------------------------------------------ */
/* or-patterns                                                         */

static void test_or(void) {
    TyCtx *tc = g_tc;
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *u8 = ty_prim(tc, P_U8);
    DPat *both = por(b, (DPat *[]){ pbool(b, false), pbool(b, true) }, 2);
    DPat *catch = por(b, (DPat *[]){ pbool(b, false), pwild(b) }, 2);
    DArm only_or[] = { A(both) };
    DArm dup_or[] = { A(pbool(b, false)), A(pbool(b, true)), A(both) };
    DArm catch_or[] = { A(pbool(b, false)), A(pbool(b, true)), A(catch) };
    DPat *cand_or = por(b, (DPat *[]){ pbool(b, true), pbool(b, false) }, 2);
    DArm just_true[] = { A(pbool(b, true)) };

    expect_analysis("bool or cover", only_or, NARM(only_or), b, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("bool or after both", dup_or, NARM(dup_or), b, true, false,
                    false, NULL, 0, (const uint32_t[]){ 2 }, 1);
    expect_analysis("bool or catch-all", catch_or, NARM(catch_or), b, true, true,
                    false, NULL, 0, NULL, 0);
    expect_useful("or cand vs true", just_true, NARM(just_true), b, cand_or, true);
    expect_useful("or cand vs both", dup_or, 2, b, cand_or, false);

    {
        DPat *lo = prange(u8, 0, 9), *m = prange(u8, 10, 19), *hi = prange(u8, 20, 255);
        DPat *o = por(u8, (DPat *[]){ lo, hi }, 2);
        DArm arms[] = { A(o), A(m) };
        DArm redun[] = { A(prange(u8, 0, 255)), A(o) };

        expect_analysis("u8 or ranges", arms, NARM(arms), u8, true, false, false,
                        NULL, 0, NULL, 0);
        expect_analysis("u8 or unreachable", redun, NARM(redun), u8, true, false,
                        false, NULL, 0, (const uint32_t[]){ 1 }, 1);
    }
}

/* ------------------------------------------------------------------ */
/* non-exhaustive foreign enum (E322)                                  */

static void test_foreign(void) {
    TyCtx *tc = g_tc;
    const Type *f = ty_adt(tc, d_foreign, NULL, 0, NULL, 0, NULL, 0);
    DPat *a = pvariant(f, 0, NULL, 0);
    DPat *bb = pvariant(f, 1, NULL, 0);
    DArm all[] = { A(a), A(bb) };
    DArm def[] = { A(a), A(bb), ADEF() };
    DArm wild[] = { A(a), A(bb), A(pwild(f)) };
    DArm one[] = { A(a) };

    expect_analysis("foreign all variants", all, NARM(all), f, true, false, true,
                    NULL, 0, NULL, 0);
    expect_analysis("foreign default", def, NARM(def), f, true, true, false, NULL,
                    0, NULL, 0);
    expect_analysis("foreign wildcard", wild, NARM(wild), f, true, true, false,
                    NULL, 0, NULL, 0);
    expect_analysis("foreign one variant", one, NARM(one), f, false, false, true,
                    (const char *const[]){ "Foreign.B" }, 1, NULL, 0);

    /* A borrow scrutinee is peeled before the constructors are split, so the
       rows are written against the value type -- which is also how pat_dpat
       builds them, because pat_check types every pattern position against the
       peeled scrutinee.  (The old shape here modelled the borrow as a single
       constructor with the variants as its one column; that made the matrix
       disagree with the checker and reported every variant arm unreachable.) */
    {
        const Type *r = ty_ref(tc, NULL, f);
        DArm rarms[] = { A(a), A(bb) };

        expect_analysis("foreign behind ref", rarms, NARM(rarms), r, true, false,
                        true, NULL, 0, NULL, 0);
    }
}

/* ------------------------------------------------------------------ */
/* void payload arity                                                  */

static void test_void_payload(void) {
    TyCtx *tc = g_tc;
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *e = ty_adt(tc, d_e, NULL, 0, NULL, 0, NULL, 0);
    DPat *unit = pvariant(e, 0, NULL, 0);
    DPat *val = pvariant(e, 1, (DPat *[]){ pwild(b) }, 1);
    DArm both[] = { A(unit), A(val) };
    DArm unit_only[] = { A(unit) };
    DArm val_only[] = { A(val) };

    /* Unit's declared void payload is erased: no sub-pattern and no parens. */
    expect_analysis("void payload both", both, NARM(both), e, true, false, false,
                    NULL, 0, NULL, 0);
    expect_analysis("void payload missing unit", val_only, NARM(val_only), e, false,
                    false, false, (const char *const[]){ "E.Unit" }, 1, NULL, 0);
    expect_analysis("void payload missing value", unit_only, NARM(unit_only), e,
                    false, false, false,
                    (const char *const[]){ "E.Value(false)", "E.Value(true)" }, 2,
                    NULL, 0);
}

int main(void) {
    g_a = arena_new();
    g_in = intern_new();
    g_tc = tyctx_new(g_a, g_in);

    memset(&g_host, 0, sizeof g_host);
    memset(g_decls, 0, sizeof g_decls);
    g_nd = 0;
    tyctx_set_host(g_tc, &g_tyhost);

    build_decls();
    test_bool();
    test_enum_payload();
    test_nested();
    test_tuple();
    test_ranges();
    test_or();
    test_foreign();
    test_void_payload();

    tyintern_free(tyctx_intern(g_tc));
    arena_free(g_a);
    intern_free(g_in);
    TEST_MAIN_END()
}
