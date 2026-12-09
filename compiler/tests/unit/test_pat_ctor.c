#include "harness.h"

#include <string.h>

#include "sema/pat_int.h"
#include "sema/tyintern.h"
#include "sema/types.h"

/* M3a A23: constructor splitting (pat_ctor.c).
   Covers the biased integer/char interval partition, signed ordering, full
   cover by two ranges, singleton ranges, bool constructors, an enum with
   payloads, single-constructor structs, wildcard heads and types that have
   no constructors.  Declarations are identified by address; a fake TyHost
   answers fields and variants from a descriptor table. */

typedef struct Variant {
    const Type *f[4];
    uint32_t n;
} Variant;

typedef struct Decl {
    uint32_t flags;
    const Type *f[4];
    uint32_t n;
    Variant v[4];
    uint32_t nv;
} Decl;

typedef struct Ctx { Arena *a; TyCtx *tc; Interner *in; } Ctx;

static Decl g_decls[16];
static Decl *g_all[16];
static uint32_t g_nd;
static Ctx g_x;

static Decl *mk_decl(uint32_t flags) {
    Decl *d = &g_decls[g_nd];

    memset(d, 0, sizeof *d);
    d->flags = flags;
    g_all[g_nd++] = d;
    return d;
}

static Decl *decl_of(const void *p) {
    for (uint32_t i = 0; i < g_nd; i++)
        if (g_all[i] == p)
            return g_all[i];
    return NULL;
}

static uint32_t host_flags(void *self, const void *decl, const void *from_unit) {
    Decl *d = decl_of(decl);
    (void)self;
    (void)from_unit;
    return d ? d->flags : 0;
}

static uint32_t host_nfields(void *self, const Type *adt) {
    Decl *d = decl_of(adt->decl);
    (void)self;
    return d ? d->n : 0;
}

static const Type *host_field(void *self, const Type *adt, uint32_t i) {
    Decl *d = decl_of(adt->decl);
    (void)self;
    return d && i < d->n ? d->f[i] : NULL;
}

static uint32_t host_nvariants(void *self, const void *decl) {
    Decl *d = decl_of(decl);
    (void)self;
    return d ? d->nv : 0;
}

static uint32_t host_variant_nfields(void *self, const Type *adt, uint32_t v) {
    Decl *d = decl_of(adt->decl);
    (void)self;
    return d && v < d->nv ? d->v[v].n : 0;
}

static const Type *host_variant_field(void *self, const Type *adt, uint32_t v, uint32_t i) {
    Decl *d = decl_of(adt->decl);
    (void)self;
    return d && v < d->nv && i < d->v[v].n ? d->v[v].f[i] : NULL;
}

static const TyHost g_host = {
    .self = NULL,
    .flags = host_flags,
    .nfields = host_nfields,
    .field = host_field,
    .nvariants = host_nvariants,
    .variant_nfields = host_variant_nfields,
    .variant_field = host_variant_field,
};

/* ------------------------------------------------------------------ */
/* DPat builders                                                       */

static DPat *d_new(DKind k, const Type *ty) {
    DPat *p = arena_alloc(g_x.a, sizeof *p);

    memset(p, 0, sizeof *p);
    p->k = k;
    p->ty = ty;
    return p;
}

static DPat *d_wild(const Type *ty) { return d_new(DP_WILD, ty); }

static DPat *d_range(const Type *ty, uint64_t lo, uint64_t hi) {
    DPat *p = d_new(DP_RANGE, ty);

    p->lo = lo;
    p->hi = hi;
    return p;
}

static DPat *d_bool(const Type *ty, bool v) {
    DPat *p = d_new(DP_BOOL, ty);

    p->variant = v ? 1 : 0;
    return p;
}

static DPat *d_variant(const Type *ty, uint32_t v, DPat **sub, uint32_t n) {
    DPat *p = d_new(DP_VARIANT, ty);

    p->variant = v;
    p->sub = sub;
    p->nsub = n;
    return p;
}

static DPat *d_single(const Type *ty, DPat **sub, uint32_t n) {
    DPat *p = d_new(DP_SINGLE, ty);

    p->sub = sub;
    p->nsub = n;
    return p;
}

static void expect_int(const PatCtor *c, uint64_t lo, uint64_t hi) {
    CHECK_EQ_INT((int)c->k, (int)PC_INT);
    CHECK_EQ_U64(c->lo, lo);
    CHECK_EQ_U64(c->hi, hi);
}

/* ------------------------------------------------------------------ */
/* integer and char intervals                                          */

static void test_u8_split(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    const DPat *heads[2];
    DPat *probe;
    PatCtorSet set;

    heads[0] = d_range(u8, 0, 9);
    heads[1] = d_range(u8, 20, 29);
    set = pat_ctor_split(x->tc, u8, heads, 2);
    CHECK_EQ_INT(set.n, 4);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 9);
    expect_int(&set.v[1], 10, 19);
    expect_int(&set.v[2], 20, 29);
    expect_int(&set.v[3], 30, 255);

    /* a wildcard head never narrows the partition */
    heads[0] = d_wild(u8);
    set = pat_ctor_split(x->tc, u8, heads, 1);
    CHECK_EQ_INT(set.n, 1);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 255);

    /* an empty column splits into the whole domain */
    set = pat_ctor_split(x->tc, u8, NULL, 0);
    CHECK_EQ_INT(set.n, 1);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 255);

    /* a singleton range cuts both neighbours */
    heads[0] = d_range(u8, 42, 42);
    set = pat_ctor_split(x->tc, u8, heads, 1);
    CHECK_EQ_INT(set.n, 3);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 41);
    expect_int(&set.v[1], 42, 42);
    expect_int(&set.v[2], 43, 255);

    /* overlap is interval-based: a wide range reaches several constructors */
    heads[0] = d_range(u8, 0, 9);
    heads[1] = d_range(u8, 20, 29);
    set = pat_ctor_split(x->tc, u8, heads, 2);
    probe = d_range(u8, 5, 25);
    CHECK(pat_ctor_match(probe, &set.v[0]));
    CHECK(pat_ctor_match(probe, &set.v[1]));
    CHECK(pat_ctor_match(probe, &set.v[2]));
    CHECK(!pat_ctor_match(probe, &set.v[3]));
}

static void test_u8_full_cover(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    const DPat *heads[2];
    PatCtorSet set;
    uint32_t lo, gaps = 0;

    heads[0] = d_range(u8, 0, 127);
    heads[1] = d_range(u8, 128, 255);
    set = pat_ctor_split(x->tc, u8, heads, 2);
    CHECK_EQ_INT(set.n, 2);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 127);
    expect_int(&set.v[1], 128, 255);
    CHECK(pat_ctor_match(heads[0], &set.v[0]));
    CHECK(!pat_ctor_match(heads[0], &set.v[1]));
    CHECK(pat_ctor_match(heads[1], &set.v[1]));

    /* the two intervals tile the domain with no gap and no overlap */
    lo = 0;
    for (uint32_t i = 0; i < set.n; i++) {
        if (set.v[i].lo != lo)
            gaps++;
        lo = (uint32_t)(set.v[i].hi + 1);
    }
    CHECK_EQ_INT(gaps, 0);
    CHECK_EQ_INT(lo, 256);
}

static void test_i8_split(Ctx *x) {
    const Type *i8 = ty_prim(x->tc, P_I8);
    uint64_t bm10, bm5, b0, b5, b10;
    const DPat *heads[2];
    PatCtorSet set;

    /* signed keys order as unsigned: -128 < -1 < 0 < 127 */
    CHECK(pat_bias(i8, true, 128) < pat_bias(i8, true, 1));
    CHECK(pat_bias(i8, true, 1) < pat_bias(i8, false, 0));
    CHECK(pat_bias(i8, false, 0) < pat_bias(i8, false, 127));
    CHECK_EQ_U64(pat_bias(i8, false, 0), (1ULL << 63));

    bm10 = pat_bias(i8, true, 10);
    bm5 = pat_bias(i8, true, 5);
    b0 = pat_bias(i8, false, 0);
    b5 = pat_bias(i8, false, 5);
    b10 = pat_bias(i8, false, 10);

    heads[0] = d_range(i8, bm10, bm5);
    heads[1] = d_range(i8, b5, b10);
    set = pat_ctor_split(x->tc, i8, heads, 2);
    CHECK_EQ_INT(set.n, 5);
    CHECK(set.covers);
    expect_int(&set.v[0], (1ULL << 63) - 128, bm10 - 1);
    expect_int(&set.v[1], bm10, bm5);
    expect_int(&set.v[2], bm5 + 1, b5 - 1);
    expect_int(&set.v[3], b5, b10);
    expect_int(&set.v[4], b10 + 1, (1ULL << 63) + 127);

    /* every interval starts after the previous one */
    for (uint32_t i = 1; i < set.n; i++)
        CHECK(set.v[i - 1].hi < set.v[i].lo);
    CHECK(set.v[2].lo <= b0 && b0 <= set.v[2].hi);
}

static void test_char_split(Ctx *x) {
    const Type *ch = ty_prim(x->tc, P_CHAR);
    const DPat *heads[1];
    PatCtorSet set;

    /* the scalar domain skips the surrogate range */
    set = pat_ctor_split(x->tc, ch, NULL, 0);
    CHECK_EQ_INT(set.n, 2);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 0xD7FF);
    expect_int(&set.v[1], 0xE000, 0x10FFFF);

    /* a singleton before the gap splits the first segment only */
    heads[0] = d_range(ch, 0x41, 0x41);
    set = pat_ctor_split(x->tc, ch, heads, 1);
    CHECK_EQ_INT(set.n, 4);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 0x40);
    expect_int(&set.v[1], 0x41, 0x41);
    expect_int(&set.v[2], 0x42, 0xD7FF);
    expect_int(&set.v[3], 0xE000, 0x10FFFF);

    /* a range covering the whole scalar space keeps both segments */
    heads[0] = d_range(ch, 0, 0x10FFFF);
    set = pat_ctor_split(x->tc, ch, heads, 1);
    CHECK_EQ_INT(set.n, 2);
    CHECK(set.covers);
    expect_int(&set.v[0], 0, 0xD7FF);
    expect_int(&set.v[1], 0xE000, 0x10FFFF);
}

/* ------------------------------------------------------------------ */
/* bool, enums, structs                                                */

static void test_bool(Ctx *x) {
    const Type *b = ty_prim(x->tc, P_BOOL);
    const DPat *heads[1];
    DPat *f, *t, **sub = NULL;
    PatCtorSet set;
    uint32_t nsub;

    heads[0] = d_wild(b);
    set = pat_ctor_split(x->tc, b, heads, 1);
    CHECK_EQ_INT(set.n, 2);
    CHECK(set.covers);
    CHECK_EQ_INT((int)set.v[0].k, (int)PC_BOOL);
    CHECK(set.v[0].value == false);
    CHECK(set.v[1].value == true);

    f = d_bool(b, false);
    t = d_bool(b, true);
    CHECK(pat_ctor_match(f, &set.v[0]));
    CHECK(!pat_ctor_match(f, &set.v[1]));
    CHECK(pat_ctor_match(t, &set.v[1]));
    CHECK(pat_ctor_match(d_wild(b), &set.v[0]));
    CHECK(pat_ctor_match(d_wild(b), &set.v[1]));

    /* a range is not a bool constructor */
    CHECK(!pat_ctor_match(d_range(b, 0, 0), &set.v[0]));

    /* a wildcard row specializes to no sub-patterns */
    CHECK(pat_ctor_specialize(x->a, d_wild(b), &set.v[1], &sub, &nsub));
    CHECK_EQ_INT(nsub, 0);
    CHECK(sub == NULL);
}

static void test_enum_payload(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    Decl *d = mk_decl(ADF_ENUM);
    const Type *e;
    const DPat *heads[1];
    DPat *v0, *v1, *inner[1], **sub = NULL;
    PatCtorSet set;
    uint32_t nsub;

    d->nv = 2;
    d->v[0].n = 1;
    d->v[0].f[0] = u8;
    e = ty_adt(x->tc, d, NULL, 0, NULL, 0, NULL, 0);

    heads[0] = d_wild(e);
    set = pat_ctor_split(x->tc, e, heads, 1);
    CHECK_EQ_INT(set.n, 2);
    CHECK(set.covers);
    CHECK_EQ_INT((int)set.v[0].k, (int)PC_VARIANT);
    CHECK_EQ_INT(set.v[0].variant, 0);
    CHECK_EQ_INT(set.v[0].nsub, 1);
    CHECK(set.v[0].subty[0] == u8);
    CHECK_EQ_INT(set.v[1].variant, 1);
    CHECK_EQ_INT(set.v[1].nsub, 0);
    CHECK(set.v[1].subty == NULL);

    v0 = d_variant(e, 0, NULL, 0);
    v1 = d_variant(e, 1, NULL, 0);
    CHECK(pat_ctor_match(v0, &set.v[0]));
    CHECK(!pat_ctor_match(v0, &set.v[1]));
    CHECK(pat_ctor_match(v1, &set.v[1]));
    CHECK(pat_ctor_match(d_wild(e), &set.v[0]));

    /* a payload pattern keeps its sub-patterns when it matches */
    inner[0] = d_range(u8, 3, 3);
    v0 = d_variant(e, 0, inner, 1);
    CHECK(pat_ctor_specialize(x->a, v0, &set.v[0], &sub, &nsub));
    CHECK_EQ_INT(nsub, 1);
    CHECK(sub == inner);
    CHECK(!pat_ctor_specialize(x->a, v0, &set.v[1], &sub, &nsub));
    CHECK_EQ_INT(nsub, 0);

    /* a wildcard row gets one fresh wildcard per payload field */
    CHECK(pat_ctor_specialize(x->a, d_wild(e), &set.v[0], &sub, &nsub));
    CHECK_EQ_INT(nsub, 1);
    CHECK_EQ_INT((int)sub[0]->k, (int)DP_WILD);
    CHECK(sub[0]->ty == u8);
}

static void test_single_struct(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    const Type *i32 = ty_prim(x->tc, P_I32);
    Decl *empty = mk_decl(ADF_STRUCT);
    Decl *pair = mk_decl(ADF_STRUCT);
    const Type *te, *tp;
    PatCtorSet set;
    DPat **sub = NULL;
    uint32_t nsub;

    pair->n = 2;
    pair->f[0] = u8;
    pair->f[1] = i32;
    tp = ty_adt(x->tc, pair, NULL, 0, NULL, 0, NULL, 0);
    set = pat_ctor_split(x->tc, tp, NULL, 0);
    CHECK_EQ_INT(set.n, 1);
    CHECK(set.covers);
    CHECK_EQ_INT((int)set.v[0].k, (int)PC_SINGLE);
    CHECK_EQ_INT(set.v[0].nsub, 2);
    CHECK(set.v[0].subty[0] == u8);
    CHECK(set.v[0].subty[1] == i32);
    CHECK(pat_ctor_match(d_single(tp, NULL, 0), &set.v[0]));
    CHECK(!pat_ctor_match(d_variant(tp, 0, NULL, 0), &set.v[0]));
    CHECK(!pat_ctor_match(d_range(tp, 0, 0), &set.v[0]));

    CHECK(pat_ctor_specialize(x->a, d_wild(tp), &set.v[0], &sub, &nsub));
    CHECK_EQ_INT(nsub, 2);
    CHECK(sub[0]->ty == u8 && sub[1]->ty == i32);

    /* a fieldless struct is still one constructor, with zero columns */
    te = ty_adt(x->tc, empty, NULL, 0, NULL, 0, NULL, 0);
    set = pat_ctor_split(x->tc, te, NULL, 0);
    CHECK_EQ_INT(set.n, 1);
    CHECK(set.covers);
    CHECK_EQ_INT((int)set.v[0].k, (int)PC_SINGLE);
    CHECK_EQ_INT(set.v[0].nsub, 0);
}

/* ------------------------------------------------------------------ */
/* wildcards and types without constructors                            */

static void test_wildcard(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    DPat *w = d_wild(u8);

    CHECK(!pat_ctor_is_default(NULL));
    CHECK(pat_ctor_is_default(w));
    CHECK(!pat_ctor_is_default(d_range(u8, 0, 1)));

    /* a NULL head is treated like a wildcard everywhere */
    CHECK(pat_ctor_match(NULL, &(PatCtor){ .k = PC_INT, .lo = 0, .hi = 0 }));
}

static void test_opaque(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    const Type *params[1] = { u8 };
    const Type *f32 = ty_prim(x->tc, P_F32);
    const Type *str = ty_str(x->tc, NULL);
    const Type *fn = ty_fn(x->tc, params, 1, u8, 0);
    const Type *var = ty_var(x->tc, VK_GENERAL, (Pos){ 1, 1 }, false);
    const Type *op[4] = { f32, str, fn, var };
    PatCtor c = { .k = PC_INT, .lo = 0, .hi = 255 };

    /* float, string, closure and inference-variable domains have no
       constructors and can only be covered by a default */
    for (uint32_t i = 0; i < 4; i++) {
        PatCtorSet set = pat_ctor_split(x->tc, op[i], NULL, 0);

        CHECK_EQ_INT(set.n, 0);
        CHECK(set.v == NULL);
        CHECK(!set.covers);
    }

    /* an opaque pattern matches no integer constructor */
    CHECK(!pat_ctor_match(d_new(DP_OPAQUE, f32), &c));
}

static void test_adt_opaque(Ctx *x) {
    const Type *u8 = ty_prim(x->tc, P_U8);
    Decl *d = mk_decl(ADF_ENUM | ADF_OPAQUE);
    const Type *e;
    const DPat *heads[1];
    PatCtorSet set;

    d->nv = 2;
    d->v[0].n = 1;
    d->v[0].f[0] = u8;
    e = ty_adt(x->tc, d, NULL, 0, NULL, 0, NULL, 0);
    heads[0] = d_wild(e);

    /* an opaque declaration has no constructors even though the host reports
       a variant count (ADF_OPAQUE) */
    set = pat_ctor_split(x->tc, e, heads, 1);
    CHECK_EQ_INT(set.n, 0);
    CHECK(!set.covers);
}

int main(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    TyCtx *tc = tyctx_new(a, in);

    g_x.a = a;
    g_x.tc = tc;
    g_x.in = in;
    tyctx_set_host(tc, &g_host);

    test_u8_split(&g_x);
    test_u8_full_cover(&g_x);
    test_i8_split(&g_x);
    test_char_split(&g_x);
    test_bool(&g_x);
    test_enum_payload(&g_x);
    test_adt_opaque(&g_x);
    test_single_struct(&g_x);
    test_wildcard(&g_x);
    test_opaque(&g_x);

    tyintern_free(tyctx_intern(tc));
    arena_free(a);
    intern_free(in);
    TEST_MAIN_END()
}
