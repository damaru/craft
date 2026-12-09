#include "harness.h"

#include <stdint.h>
#include <string.h>

#include "sema/traits.h"
#include "sema/tyintern.h"
#include "sema/types.h"

/* M3a A20: Copy, Zeroable (with blame), Drop, GC carrying, the §4.8 cast
   table and the parameter oracle, over a fake TyHost. Declarations are
   identified by their address; the host answers fields, variants and
   discriminants from a small descriptor table. Variant payloads written as
   TY_PARAM are substituted from the ADT's type arguments, so Option/Result
   can be exercised generically. */

typedef struct Variant {
    const Type *f[4];
    uint32_t n;
    bool has_disc;
    uint64_t disc;
} Variant;

typedef struct Decl {
    uint32_t flags;
    const Type *f[4];
    uint32_t n;
    Variant v[6];
    uint32_t nv;
} Decl;

typedef struct Host {
    Decl *ds[40];
    uint32_t nd;
} Host;

static Decl g_decls[40];
static uint32_t g_nd;
static Host g_host;
static TyCtx *g_tc;
static int g_types;

static Decl *mk(uint32_t flags) {
    Decl *d = &g_decls[g_nd++];

    memset(d, 0, sizeof *d);
    d->flags = flags;
    g_host.ds[g_host.nd++] = d;
    return d;
}

static void add_field(Decl *d, const Type *t) { d->f[d->n++] = t; }

static Variant *add_variant(Decl *d) { return &d->v[d->nv++]; }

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

static uint32_t host_nfields(void *self, const Type *adt) {
    Decl *d = decl_of(adt->decl);

    (void)self;
    return d ? d->n : 0;
}

static const Type *host_field(void *self, const Type *adt, uint32_t i) {
    Decl *d = decl_of(adt->decl);

    (void)self;
    if (!d || i >= d->n)
        return NULL;
    return subst(d->f[i], adt);
}

static uint32_t host_nvariants(void *self, const void *decl) {
    Decl *d = decl_of(decl);

    (void)self;
    return d ? d->nv : 0;
}

static uint32_t host_variant_nfields(void *self, const Type *adt, uint32_t v) {
    Decl *d = decl_of(adt->decl);

    (void)self;
    if (!d || v >= d->nv)
        return 0;
    return d->v[v].n;
}

static const Type *host_variant_field(void *self, const Type *adt, uint32_t v, uint32_t i) {
    Decl *d = decl_of(adt->decl);

    (void)self;
    if (!d || v >= d->nv || i >= d->v[v].n)
        return NULL;
    return subst(d->v[v].f[i], adt);
}

static bool host_variant_disc(void *self, const void *decl, uint32_t v, uint64_t *bits) {
    Decl *d = decl_of(decl);

    (void)self;
    if (!d || v >= d->nv || !d->v[v].has_disc)
        return false;
    *bits = d->v[v].disc;
    return true;
}

static const TyHost g_tyhost = {
    .self = &g_host,
    .flags = host_flags,
    .nfields = host_nfields,
    .field = host_field,
    .nvariants = host_nvariants,
    .variant_nfields = host_variant_nfields,
    .variant_field = host_variant_field,
    .variant_disc = host_variant_disc,
};

/* ------------------------------------------------------------------ */

static void expect_traits(const char *what, const Type *t, bool copy, bool zero, bool drop) {
    bool c = ty_is_copy(g_tc, t), z = ty_is_zeroable(g_tc, t), d = ty_needs_drop(g_tc, t);

    g_types++;
    if (c != copy || z != zero || d != drop) {
        fprintf(stderr, "traits %s: copy %d/%d zero %d/%d drop %d/%d\n", what,
                (int)c, (int)copy, (int)z, (int)zero, (int)d, (int)drop);
        sc_fails++;
    }
}

static void expect_blame(const char *what, const Type *t, const Type *want) {
    const Type *got = ty_zeroable_blame(g_tc, t);

    if (got != want) {
        fprintf(stderr, "blame %s: got %p want %p\n", what, (const void *)got, (const void *)want);
        sc_fails++;
    }
}

static void expect_gc(const char *what, const Type *t, bool want) {
    bool got = ty_is_gc_carrying(g_tc, t);

    if (got != want) {
        fprintf(stderr, "gc %s: got %d want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
}

static void expect_cast(const char *what, const Type *from, const Type *to, enum CastClass want) {
    enum CastClass got = cast_class(g_tc, from, to);

    if (got != want) {
        fprintf(stderr, "cast %s: got %d want %d\n", what, (int)got, (int)want);
        sc_fails++;
    }
}

/* ------------------------------------------------------------------ */

static void test_prims(void) {
    static const struct { PrimKind k; const char *n; } p[] = {
        { P_I8, "i8" }, { P_I16, "i16" }, { P_I32, "i32" }, { P_I64, "i64" },
        { P_U8, "u8" }, { P_U16, "u16" }, { P_U32, "u32" }, { P_U64, "u64" },
        { P_ISIZE, "isize" }, { P_USIZE, "usize" },
        { P_C_CHAR, "c_char" }, { P_C_SCHAR, "c_schar" }, { P_C_UCHAR, "c_uchar" },
        { P_C_SHORT, "c_short" }, { P_C_USHORT, "c_ushort" },
        { P_C_INT, "c_int" }, { P_C_UINT, "c_uint" },
        { P_C_LONG, "c_long" }, { P_C_ULONG, "c_ulong" },
        { P_C_LLONG, "c_llong" }, { P_C_ULLONG, "c_ullong" },
        { P_C_SSIZE, "c_ssize" },
        { P_F32, "f32" }, { P_F64, "f64" },
        { P_BOOL, "bool" }, { P_CHAR, "char" }, { P_VOID, "void" },
    };

    for (uint32_t i = 0; i < sizeof p / sizeof p[0]; i++)
        expect_traits(p[i].n, ty_prim(g_tc, p[i].k), true, true, false);
    expect_traits("err", ty_err(g_tc), true, true, false);
}

static void test_shapes(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *f32 = ty_prim(tc, P_F32);
    const Type *own = ty_own(tc, i32);
    const Type *gc = ty_gc(tc, i32);
    const ConstTerm *four = cterm_val(tc, 4);
    const ConstTerm *eight = cterm_val(tc, 8);
    const Type *tuple[2] = { i32, u8 };
    const Type *bad_tuple[2] = { i32, own };
    const Type *params[1] = { i32 };

    expect_traits("str", ty_str(tc, NULL), true, true, false);
    expect_traits("ptr(i32)", ty_ptr(tc, i32), true, true, false);
    expect_traits("const(i32)", ty_const(tc, i32), true, true, false);
    expect_traits("const(own)", ty_const(tc, own), false, false, false);
    expect_traits("own(i32)", own, false, false, true);
    expect_traits("gc(i32)", gc, true, false, false);
    expect_traits("ref(i32)", ty_ref(tc, NULL, i32), true, false, false);
    expect_traits("mut(i32)", ty_mut(tc, NULL, i32), false, false, false);
    expect_traits("slice(i32)", ty_slice(tc, NULL, i32, false), true, true, false);
    expect_traits("slice_mut(i32)", ty_slice(tc, NULL, i32, true), false, true, false);
    expect_traits("[4]i32", ty_array(tc, i32, four), true, true, false);
    expect_traits("[4]own", ty_array(tc, own, four), false, false, true);
    expect_traits("(i32, u8)", ty_tuple(tc, tuple, 2), true, true, false);
    expect_traits("(i32, own)", ty_tuple(tc, bad_tuple, 2), false, false, true);
    expect_traits("fn", ty_fn(tc, params, 1, i32, 0), true, false, false);
    expect_traits("vec(f32, 8)", ty_vec(tc, f32, eight), true, true, false);
    expect_traits("vec(own, 4)", ty_vec(tc, own, four), true, true, false);
    expect_traits("mask(8)", ty_mask(tc, eight), true, true, false);
    expect_traits("dyn_ref", ty_dyn(tc, DYN_REF, NULL, NULL, 0, NULL, 0), true, false, false);
    expect_traits("dyn_mut", ty_dyn(tc, DYN_MUT, NULL, NULL, 0, NULL, 0), false, false, false);
    expect_traits("dyn_own", ty_dyn(tc, DYN_OWN, NULL, NULL, 0, NULL, 0), false, false, true);
    expect_traits("var", ty_var(tc, VK_GENERAL, (Pos){ 0, 0 }, false), false, false, false);
    expect_traits("param(no oracle)", ty_param(tc, &g_decls[0], 0), false, false, false);
}

static Decl *d_empty, *d_pair, *d_badpair, *d_nested, *d_nocopy, *d_drop, *d_opaque;
static Decl *d_held, *d_intr, *d_gcfield, *d_gcind, *d_refield, *d_ownfield, *d_union;
static Decl *d_gcdecl, *d_nested_gc;
static Decl *d_plain, *d_payload, *d_option, *d_result, *d_disc_own, *d_disc_ok;
static Decl *d_nonzero, *d_enum_nodisc_own, *d_gc_enum, *d_empty_enum;

static void build_decls(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *own = ty_own(tc, i32);
    const Type *gc = ty_gc(tc, i32);
    Variant *v;

    d_empty = mk(ADF_STRUCT);
    d_pair = mk(ADF_STRUCT);
    add_field(d_pair, i32);
    add_field(d_pair, u8);
    d_badpair = mk(ADF_STRUCT);
    add_field(d_badpair, i32);
    add_field(d_badpair, own);
    d_nested = mk(ADF_STRUCT);
    add_field(d_nested, ty_adt(tc, d_badpair, NULL, 0, NULL, 0, NULL, 0));
    d_nocopy = mk(ADF_STRUCT | ADF_NO_COPY);
    add_field(d_nocopy, i32);
    d_drop = mk(ADF_STRUCT | ADF_HAS_DROP);
    add_field(d_drop, i32);
    d_opaque = mk(ADF_STRUCT | ADF_OPAQUE);
    add_field(d_opaque, i32);
    d_held = mk(ADF_HELD);
    d_intr = mk(ADF_STRUCT | ADF_INTRINSIC_ZEROABLE);
    add_field(d_intr, own);
    d_gcfield = mk(ADF_STRUCT);
    add_field(d_gcfield, gc);
    d_gcind = mk(ADF_STRUCT);
    add_field(d_gcind, ty_own(tc, gc));
    d_refield = mk(ADF_STRUCT);
    add_field(d_refield, ty_ref(tc, NULL, i32));
    d_ownfield = mk(ADF_STRUCT);
    add_field(d_ownfield, own);
    d_union = mk(ADF_UNION);
    add_field(d_union, i32);
    add_field(d_union, own);
    d_gcdecl = mk(ADF_STRUCT | ADF_GC_CARRYING);
    d_nested_gc = mk(ADF_STRUCT);
    add_field(d_nested_gc, ty_adt(tc, d_gcfield, NULL, 0, NULL, 0, NULL, 0));

    d_plain = mk(ADF_ENUM);
    add_variant(d_plain);
    add_variant(d_plain);
    add_variant(d_plain);
    d_payload = mk(ADF_ENUM);
    v = add_variant(d_payload);
    v->f[v->n++] = i32;
    v = add_variant(d_payload);
    v->f[v->n++] = own;
    d_option = mk(ADF_ENUM);
    add_variant(d_option); /* None */
    v = add_variant(d_option);
    v->f[v->n++] = ty_param(tc, d_option, 0); /* Some(T) */
    d_result = mk(ADF_ENUM);
    v = add_variant(d_result);
    v->f[v->n++] = ty_param(tc, d_result, 0); /* Ok(T) */
    v = add_variant(d_result);
    v->f[v->n++] = ty_param(tc, d_result, 1); /* Err(E) */
    d_disc_own = mk(ADF_ENUM);
    v = add_variant(d_disc_own);
    v->f[v->n++] = own;
    v->has_disc = true;
    v->disc = 0;
    add_variant(d_disc_own);
    d_disc_ok = mk(ADF_ENUM);
    v = add_variant(d_disc_ok);
    v->f[v->n++] = i32;
    v->has_disc = true;
    v->disc = 0;
    v = add_variant(d_disc_ok);
    v->f[v->n++] = own;
    v->has_disc = true;
    v->disc = 1;
    d_nonzero = mk(ADF_ENUM);
    v = add_variant(d_nonzero);
    v->f[v->n++] = i32;
    v->has_disc = true;
    v->disc = 5;
    v = add_variant(d_nonzero);
    v->f[v->n++] = i32;
    d_enum_nodisc_own = mk(ADF_ENUM);
    v = add_variant(d_enum_nodisc_own);
    v->f[v->n++] = own;
    v = add_variant(d_enum_nodisc_own);
    v->f[v->n++] = i32;
    d_gc_enum = mk(ADF_ENUM);
    v = add_variant(d_gc_enum);
    v->f[v->n++] = gc;
    v = add_variant(d_gc_enum);
    v->f[v->n++] = i32;
    d_empty_enum = mk(ADF_ENUM);
}

static void test_adts(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *own = ty_own(tc, i32);
    const Type *str = ty_str(tc, region_static(tc));
    const Type *arg_own[1] = { own };
    const Type *arg_i32[1] = { i32 };
    const Type *res_ok[2] = { i32, str };
    const Type *res_own[2] = { i32, own };
    const Type *res_bad[2] = { own, str };

    expect_traits("struct empty", ty_adt(tc, d_empty, NULL, 0, NULL, 0, NULL, 0), true, true, false);
    expect_traits("struct pair", ty_adt(tc, d_pair, NULL, 0, NULL, 0, NULL, 0), true, true, false);
    expect_traits("struct own field", ty_adt(tc, d_badpair, NULL, 0, NULL, 0, NULL, 0), false, false, true);
    expect_traits("struct nested own", ty_adt(tc, d_nested, NULL, 0, NULL, 0, NULL, 0), false, false, true);
    expect_traits("no_copy", ty_adt(tc, d_nocopy, NULL, 0, NULL, 0, NULL, 0), false, true, false);
    expect_traits("has_drop", ty_adt(tc, d_drop, NULL, 0, NULL, 0, NULL, 0), false, false, true);
    expect_traits("opaque", ty_adt(tc, d_opaque, NULL, 0, NULL, 0, NULL, 0), false, false, false);
    expect_traits("held", ty_adt(tc, d_held, NULL, 0, NULL, 0, NULL, 0), false, true, false);
    expect_traits("intrinsic zeroable", ty_adt(tc, d_intr, NULL, 0, NULL, 0, NULL, 0),
                  false, true, true);
    expect_traits("struct gc field", ty_adt(tc, d_gcfield, NULL, 0, NULL, 0, NULL, 0),
                  true, false, false);
    expect_traits("struct ref field", ty_adt(tc, d_refield, NULL, 0, NULL, 0, NULL, 0),
                  true, false, false);
    expect_traits("union own", ty_adt(tc, d_union, NULL, 0, NULL, 0, NULL, 0), false, false, true);
    expect_traits("gc decl", ty_adt(tc, d_gcdecl, NULL, 0, NULL, 0, NULL, 0), true, true, false);
    expect_traits("plain enum", ty_adt(tc, d_plain, NULL, 0, NULL, 0, NULL, 0), true, true, false);
    expect_traits("payload enum", ty_adt(tc, d_payload, NULL, 0, NULL, 0, NULL, 0),
                  false, true, true);
    expect_traits("Option(i32)", ty_adt(tc, d_option, arg_i32, 1, NULL, 0, NULL, 0),
                  true, true, false);
    expect_traits("Option(own)", ty_adt(tc, d_option, arg_own, 1, NULL, 0, NULL, 0),
                  false, true, true);
    expect_traits("Result(i32, str)", ty_adt(tc, d_result, res_ok, 2, NULL, 0, NULL, 0),
                  true, true, false);
    expect_traits("Result(i32, own)", ty_adt(tc, d_result, res_own, 2, NULL, 0, NULL, 0),
                  false, true, true);
    expect_traits("Result(own, str)", ty_adt(tc, d_result, res_bad, 2, NULL, 0, NULL, 0),
                  false, false, true);
    expect_traits("enum disc0 own", ty_adt(tc, d_disc_own, NULL, 0, NULL, 0, NULL, 0),
                  false, false, true);
    expect_traits("enum disc0 ok", ty_adt(tc, d_disc_ok, NULL, 0, NULL, 0, NULL, 0),
                  false, true, true);
    expect_traits("enum non-zero disc", ty_adt(tc, d_nonzero, NULL, 0, NULL, 0, NULL, 0),
                  true, false, false);
    expect_traits("enum nodisc own", ty_adt(tc, d_enum_nodisc_own, NULL, 0, NULL, 0, NULL, 0),
                  false, false, true);
    expect_traits("enum gc payload", ty_adt(tc, d_gc_enum, NULL, 0, NULL, 0, NULL, 0),
                  true, false, false);
    expect_traits("empty enum", ty_adt(tc, d_empty_enum, NULL, 0, NULL, 0, NULL, 0),
                  true, false, false);
}

static void test_closures(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *params[1] = { i32 };
    const Type *fn = ty_fn(tc, params, 1, i32, 0);

    expect_traits("ref closure", ty_ref(tc, NULL, fn), true, false, false);
    expect_traits("mut closure", ty_mut(tc, NULL, fn), false, false, false);
    expect_traits("own closure", ty_own(tc, fn), false, false, true);
    expect_traits("gc closure", ty_gc(tc, fn), true, false, false);
}

static void test_blame(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *own = ty_own(tc, i32);
    const Type *gc = ty_gc(tc, i32);
    const Type *badpair = ty_adt(tc, d_badpair, NULL, 0, NULL, 0, NULL, 0);
    const Type *nested = ty_adt(tc, d_nested, NULL, 0, NULL, 0, NULL, 0);
    const Type *ownfield = ty_adt(tc, d_ownfield, NULL, 0, NULL, 0, NULL, 0);
    const Type *gcfield = ty_adt(tc, d_gcfield, NULL, 0, NULL, 0, NULL, 0);
    const Type *gcind = ty_adt(tc, d_gcind, NULL, 0, NULL, 0, NULL, 0);
    const Type *uniont = ty_adt(tc, d_union, NULL, 0, NULL, 0, NULL, 0);
    const Type *plain = ty_adt(tc, d_plain, NULL, 0, NULL, 0, NULL, 0);
    const Type *held = ty_adt(tc, d_held, NULL, 0, NULL, 0, NULL, 0);
    const Type *intr = ty_adt(tc, d_intr, NULL, 0, NULL, 0, NULL, 0);
    const Type *disc_own = ty_adt(tc, d_disc_own, NULL, 0, NULL, 0, NULL, 0);
    const Type *disc_ok = ty_adt(tc, d_disc_ok, NULL, 0, NULL, 0, NULL, 0);
    const Type *nonzero = ty_adt(tc, d_nonzero, NULL, 0, NULL, 0, NULL, 0);
    const Type *nodisc_own = ty_adt(tc, d_enum_nodisc_own, NULL, 0, NULL, 0, NULL, 0);
    const Type *opaque = ty_adt(tc, d_opaque, NULL, 0, NULL, 0, NULL, 0);
    const Type *bad_res[2] = { own, ty_str(tc, region_static(tc)) };
    const Type *result_bad = ty_adt(tc, d_result, bad_res, 2, NULL, 0, NULL, 0);
    const Type *bad_tuple[2] = { i32, own };
    const Type *params[1] = { i32 };
    const Type *fn = ty_fn(tc, params, 1, i32, 0);
    const Type *array = ty_array(tc, own, cterm_val(tc, 4));

    expect_blame("i32", i32, NULL);
    expect_blame("pair", ty_adt(tc, d_pair, NULL, 0, NULL, 0, NULL, 0), NULL);
    expect_blame("plain", plain, NULL);
    expect_blame("held", held, NULL);
    expect_blame("intrinsic", intr, NULL);
    expect_blame("disc0 ok", disc_ok, NULL);
    expect_blame("own", own, own);
    expect_blame("tuple", ty_tuple(tc, bad_tuple, 2), own);
    expect_blame("array", array, own);
    expect_blame("const own", ty_const(tc, own), own);
    expect_blame("badpair", badpair, own);
    expect_blame("nested", nested, own);
    expect_blame("ownfield", ownfield, own);
    expect_blame("union", uniont, own);
    expect_blame("gcfield", gcfield, gc);
    expect_blame("gc behind own", gcind, ty_own(tc, gc));
    expect_blame("disc0 own", disc_own, own);
    expect_blame("nodisc own", nodisc_own, own);
    expect_blame("nonzero", nonzero, nonzero);
    expect_blame("opaque", opaque, opaque);
    expect_blame("result bad", result_bad, own);
    expect_blame("mut", ty_mut(tc, NULL, i32), ty_mut(tc, NULL, i32));
    expect_blame("fn", fn, fn);
    (void)plain;
}

static void test_gc(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *gc = ty_gc(tc, i32);
    const ConstTerm *four = cterm_val(tc, 4);
    const Type *tuple[2] = { gc, i32 };
    const Type *params[1] = { i32 };
    const Type *fn_gc = ty_fn(tc, params, 1, gc, 0);

    expect_gc("gc", gc, true);
    expect_gc("const gc", ty_const(tc, gc), true);
    expect_gc("array gc", ty_array(tc, gc, four), true);
    expect_gc("vec gc", ty_vec(tc, gc, four), true);
    expect_gc("tuple gc", ty_tuple(tc, tuple, 2), true);
    expect_gc("struct gc field", ty_adt(tc, d_gcfield, NULL, 0, NULL, 0, NULL, 0), true);
    expect_gc("nested struct gc", ty_adt(tc, d_nested_gc, NULL, 0, NULL, 0, NULL, 0), true);
    expect_gc("enum gc payload", ty_adt(tc, d_gc_enum, NULL, 0, NULL, 0, NULL, 0), true);
    expect_gc("gc decl", ty_adt(tc, d_gcdecl, NULL, 0, NULL, 0, NULL, 0), true);

    expect_gc("struct no gc", ty_adt(tc, d_pair, NULL, 0, NULL, 0, NULL, 0), false);
    expect_gc("plain enum", ty_adt(tc, d_plain, NULL, 0, NULL, 0, NULL, 0), false);
    expect_gc("own gc", ty_own(tc, gc), false);
    expect_gc("ref gc", ty_ref(tc, NULL, gc), false);
    expect_gc("mut gc", ty_mut(tc, NULL, gc), false);
    expect_gc("ptr gc", ty_ptr(tc, gc), false);
    expect_gc("slice gc", ty_slice(tc, NULL, gc, false), false);
    expect_gc("fn returning gc", fn_gc, false);
    expect_gc("struct own gc", ty_adt(tc, d_gcind, NULL, 0, NULL, 0, NULL, 0), false);
    expect_gc("held", ty_adt(tc, d_held, NULL, 0, NULL, 0, NULL, 0), false);
}

typedef struct Oracle {
    bool ans[3][3];
    bool seen[3];
} Oracle;

static bool oracle_answer(void *self, const Type *p, ParamQ q) {
    Oracle *o = self;
    uint32_t i = p->idx;

    if ((unsigned)q < 3)
        o->seen[q] = true;
    if (i < 3 && (unsigned)q < 3)
        return o->ans[i][q];
    return false;
}

static void test_oracle(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    int decl = 0;
    const Type *p0, *p1, *p2;
    const Type *arr, *tup, *opt;
    const Type *tup_args[2];
    const Type *opt_args[1];
    const Type *res_args[2];
    Oracle o;

    memset(&o, 0, sizeof o);
    tyctx_set_param_oracle(tc, NULL, NULL);
    p0 = ty_param(tc, &decl, 0);
    p1 = ty_param(tc, &decl, 1);
    p2 = ty_param(tc, &decl, 2);
    expect_traits("p0 no oracle", p0, false, false, false);
    expect_traits("p1 no oracle", p1, false, false, false);
    expect_traits("p2 no oracle", p2, false, false, false);

    o.ans[0][PQ_COPY] = true;
    o.ans[0][PQ_ZEROABLE] = true;
    o.ans[2][PQ_COPY] = false;
    o.ans[1][PQ_NEEDS_DROP] = true;
    tyctx_set_param_oracle(tc, oracle_answer, &o);

    expect_traits("p0 oracle", p0, true, true, false);
    expect_traits("p1 oracle", p1, false, false, true);
    expect_traits("p2 oracle", p2, false, false, false);
    arr = ty_array(tc, p0, cterm_val(tc, 4));
    expect_traits("array p0", arr, true, true, false);
    tup_args[0] = p0;
    tup_args[1] = p1;
    tup = ty_tuple(tc, tup_args, 2);
    expect_traits("tuple p0 p1", tup, false, false, true);
    opt_args[0] = p0;
    opt = ty_adt(tc, d_option, opt_args, 1, NULL, 0, NULL, 0);
    expect_traits("Option(p0)", opt, true, true, false);
    res_args[0] = p1;
    res_args[1] = i32;
    expect_traits("Result(p1, i32)", ty_adt(tc, d_result, res_args, 2, NULL, 0, NULL, 0),
                  false, false, true);
    CHECK(o.seen[PQ_COPY]);
    CHECK(o.seen[PQ_ZEROABLE]);
    CHECK(o.seen[PQ_NEEDS_DROP]);
    tyctx_set_param_oracle(tc, NULL, NULL);
}

static void test_cast(void) {
    TyCtx *tc = g_tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *i64 = ty_prim(tc, P_I64);
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *u32 = ty_prim(tc, P_U32);
    const Type *usize = ty_prim(tc, P_USIZE);
    const Type *uchar = ty_prim(tc, P_C_UCHAR);
    const Type *f32 = ty_prim(tc, P_F32);
    const Type *f64 = ty_prim(tc, P_F64);
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *ch = ty_prim(tc, P_CHAR);
    const Type *plain = ty_adt(tc, d_plain, NULL, 0, NULL, 0, NULL, 0);
    const Type *payload = ty_adt(tc, d_payload, NULL, 0, NULL, 0, NULL, 0);
    const Type *stru = ty_adt(tc, d_empty, NULL, 0, NULL, 0, NULL, 0);
    const Type *ptr = ty_ptr(tc, i32);
    const Type *cptr = ty_ptr(tc, ty_const(tc, i32));

    expect_cast("i32->i64", i32, i64, CAST_INT_INT);
    expect_cast("u8->usize", u8, usize, CAST_INT_INT);
    expect_cast("i32->f64", i32, f64, CAST_INT_FLOAT);
    expect_cast("f32->f64", f32, f64, CAST_FLOAT_FLOAT);
    expect_cast("f64->i32", f64, i32, CAST_FLOAT_INT);
    expect_cast("f64->u8", f64, u8, CAST_FLOAT_INT);
    expect_cast("bool->i32", b, i32, CAST_BOOL_INT);
    expect_cast("bool->u8", b, u8, CAST_BOOL_INT);
    expect_cast("bool->f32", b, f32, CAST_NONE);
    expect_cast("bool->char", b, ch, CAST_NONE);
    expect_cast("char->i32", ch, i32, CAST_CHAR_INT);
    expect_cast("char->u32", ch, u32, CAST_CHAR_INT);
    expect_cast("u8->char", u8, ch, CAST_U8_CHAR);
    expect_cast("c_uchar->char", uchar, ch, CAST_INT_CHAR);
    expect_cast("i32->char", i32, ch, CAST_INT_CHAR);
    expect_cast("char->f32", ch, f32, CAST_NONE);
    expect_cast("enum->i32", plain, i32, CAST_ENUM_INT);
    expect_cast("enum->u8", plain, u8, CAST_ENUM_INT);
    expect_cast("payload enum->i32", payload, i32, CAST_NONE);
    expect_cast("enum->f32", plain, f32, CAST_NONE);
    expect_cast("struct->i32", stru, i32, CAST_NONE);
    expect_cast("ptr->ptr", ptr, ptr, CAST_PTR_ADD_CONST);
    expect_cast("ptr->ptr const", ptr, cptr, CAST_PTR_ADD_CONST);
    expect_cast("cptr->cptr", cptr, cptr, CAST_PTR_ADD_CONST);
    expect_cast("cptr->ptr", cptr, ptr, CAST_UNSAFE);
    expect_cast("ptr->ptr other", ptr, ty_ptr(tc, u8), CAST_UNSAFE);
    expect_cast("ptr->int", ptr, i64, CAST_UNSAFE);
    expect_cast("ptr->ref", ptr, ty_ref(tc, NULL, i32), CAST_UNSAFE);
    expect_cast("ref->ptr", ty_ref(tc, NULL, i32), ptr, CAST_UNSAFE);
    expect_cast("own->ptr", ty_own(tc, i32), ptr, CAST_UNSAFE);
    expect_cast("mut->ptr", ty_mut(tc, NULL, i32), ptr, CAST_UNSAFE);
    expect_cast("int->ptr", i32, ptr, CAST_UNSAFE);
    expect_cast("gc->own", ty_gc(tc, i32), ty_own(tc, i32), CAST_UNSAFE);
    expect_cast("gc->own other", ty_gc(tc, i32), ty_own(tc, u8), CAST_NONE);
    expect_cast("gc->int", ty_gc(tc, i32), i32, CAST_NONE);
    expect_cast("ptr->own", ptr, ty_own(tc, i32), CAST_UNSAFE);
    expect_cast("own->own", ty_own(tc, i32), ty_own(tc, i32), CAST_NONE);
    expect_cast("own->int", ty_own(tc, i32), i32, CAST_NONE);
    expect_cast("str->ptr", ty_str(tc, NULL), ty_ptr(tc, u8), CAST_NONE);
    expect_cast("int->str", i32, ty_str(tc, NULL), CAST_NONE);
    expect_cast("err->int", ty_err(tc), i32, CAST_INT_INT);
    expect_cast("int->err", i32, ty_err(tc), CAST_INT_INT);
    expect_cast("f32->char", f32, ch, CAST_NONE);
    expect_cast("bool->bool", b, b, CAST_NONE);
    expect_cast("char->char", ch, ch, CAST_NONE);
    expect_cast("array->array", ty_array(tc, i32, cterm_val(tc, 2)),
                ty_array(tc, i32, cterm_val(tc, 4)), CAST_NONE);
}

static void test_predicates(void) {
    TyCtx *tc = g_tc;
    const Type *plain = ty_adt(tc, d_plain, NULL, 0, NULL, 0, NULL, 0);
    const Type *payload = ty_adt(tc, d_payload, NULL, 0, NULL, 0, NULL, 0);
    const Type *stru = ty_adt(tc, d_empty, NULL, 0, NULL, 0, NULL, 0);
    const Type *empty_enum = ty_adt(tc, d_empty_enum, NULL, 0, NULL, 0, NULL, 0);
    const Type *cint = ty_prim(tc, P_C_INT);
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *f32 = ty_prim(tc, P_F32);
    const Type *b = ty_prim(tc, P_BOOL);

    CHECK(ty_is_castable_plain_enum(tc, plain));
    CHECK(!ty_is_castable_plain_enum(tc, payload));
    CHECK(!ty_is_castable_plain_enum(tc, stru));
    CHECK(!ty_is_castable_plain_enum(tc, empty_enum));
    CHECK(!ty_is_castable_plain_enum(tc, i32));

    CHECK(ty_is_integer_req(i32));
    CHECK(ty_is_integer_req(cint));
    CHECK(!ty_is_integer_req(f32));
    CHECK(!ty_is_integer_req(b));
}

int main(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();

    g_tc = tyctx_new(a, in);
    memset(&g_host, 0, sizeof g_host);
    memset(g_decls, 0, sizeof g_decls);
    g_nd = 0;
    tyctx_set_host(g_tc, &g_tyhost);

    build_decls();
    test_prims();
    test_shapes();
    test_adts();
    test_closures();
    test_blame();
    test_gc();
    test_oracle();
    test_cast();
    test_predicates();

    CHECK(g_types >= 60);

    tyintern_free(tyctx_intern(g_tc));
    arena_free(a);
    intern_free(in);
    TEST_MAIN_END()
}
