#include "harness.h"

#include <string.h>

#include "base/diag_int.h"
#include "ct/ct.h"
#include "lower/cwriter.h"
#include "sema/hir.h"
#include "sema/sema.h"

/* M2e e09: the LayoutTypeOps adapter and the compile-time size/align/offset
   queries over a hand-built typed HIR unit.  Expected values are the C rules
   of the host LayoutModel (i32 = 4/4, i64 = 8/8, u8 = 1/1). */

static const Pos P = { 0, 0 };

static Sym sym(Sema *s, const char *n) {
    return intern(s->in, n, strlen(n));
}

static HirTy *named(Sema *s, HirDef *d) {
    HirTy *t = hty_new(s, HT_NAME, P);

    t->def = d;
    return t;
}

static HirTy *prim(Sema *s, const char *n) {
    return named(s, hdef_new(s, DK_PRIM, sym(s, n), P, NULL));
}

static HirDef *field(Sema *s, const char *n, HirTy *t) {
    HirDef *d = hdef_new(s, DK_FIELD, sym(s, n), P, NULL);

    d->as.field.ty = t;
    return d;
}

static HirDef *strukt(Sema *s, const char *n, HirDef **fs, uint32_t nf) {
    HirDef *d = hdef_new(s, DK_STRUCT, sym(s, n), P, NULL);

    d->as.agg.fields.v = arena_alloc(s->arena, nf * sizeof *d->as.agg.fields.v);
    memcpy(d->as.agg.fields.v, fs, nf * sizeof *fs);
    d->as.agg.fields.n = nf;
    return d;
}

static HirDef *variant(Sema *s, HirDef *en, const char *n, HirTy **pl,
                       uint32_t np) {
    HirDef *d = hdef_new(s, DK_VARIANT, sym(s, n), P, NULL);

    d->parent = en;
    if (np) {
        d->as.variant.payload.v =
            arena_alloc(s->arena, np * sizeof *d->as.variant.payload.v);
        memcpy(d->as.variant.payload.v, pl, np * sizeof *pl);
    }
    d->as.variant.payload.n = np;
    return d;
}

static HirDef *enm(Sema *s, const char *n, HirDef **vs, uint32_t nv) {
    HirDef *d = hdef_new(s, DK_ENUM, sym(s, n), P, NULL);

    d->as.en.variants.v = arena_alloc(s->arena, nv * sizeof *d->as.en.variants.v);
    memcpy(d->as.en.variants.v, vs, nv * sizeof *vs);
    d->as.en.variants.n = nv;
    return d;
}

static HirTy *tuple(Sema *s, HirTy **v, uint32_t n) {
    HirTy *t = hty_new(s, HT_TUPLE, P);

    t->args.v = arena_alloc(s->arena, n * sizeof *t->args.v);
    memcpy(t->args.v, v, n * sizeof *v);
    t->args.n = n;
    return t;
}

static HirTy *array(Sema *s, HirTy *elem, uint64_t n) {
    HirTy *t = hty_new(s, HT_ARRAY, P);

    t->inner = elem;
    t->len = hexpr_new(s, HX_INT, P);
    t->len->lit.u.i.mag = n;
    return t;
}

static int last_code(Sema *s) {
    const Diags *d = s->diags;

    return d->n ? (int)d->v[d->n - 1].code : 0;
}

int main(void) {
    Sema *s = sema_new(NULL);
    HirUnit u;
    const LayoutTypeOps *ops;
    HirTy *u8, *i32, *i64, *mixed, *packed, *aligned, *payload_enum;
    HirTy *tup, *arr8, *arr32, *param;
    HirDef *ms, *ps, *as, *en, *tp;
    HirDef *mf[3], *pf[3], *af[1], *vs[3];
    HirTy *pl[3];
    uint64_t sz = 0, al = 0, off = 0;

    memset(&u, 0, sizeof u);
    u8 = prim(s, "u8");
    i32 = prim(s, "i32");
    i64 = prim(s, "i64");

    mf[0] = field(s, "a", u8);
    mf[1] = field(s, "b", i32);
    mf[2] = field(s, "c", u8);
    ms = strukt(s, "Mixed", mf, 3);
    mixed = named(s, ms);

    pf[0] = field(s, "a", u8);
    pf[1] = field(s, "b", i32);
    pf[2] = field(s, "c", u8);
    ps = strukt(s, "Packed", pf, 3);
    ps->as.agg.pragmas = PR_PACKED;
    packed = named(s, ps);

    af[0] = field(s, "x", i32);
    as = strukt(s, "Aligned", af, 1);
    as->as.agg.pragmas = PR_ALIGN;
    as->as.agg.align = 32;
    aligned = named(s, as);

    vs[0] = variant(s, NULL, "None", NULL, 0);
    pl[0] = i32;
    vs[1] = variant(s, NULL, "One", pl, 1);
    pl[0] = u8;
    pl[1] = i64;
    vs[2] = variant(s, NULL, "Two", pl, 2);
    en = enm(s, "Payload", vs, 3);
    for (uint32_t i = 0; i < 3; i++)
        vs[i]->parent = en;
    payload_enum = named(s, en);

    pl[0] = u8;
    pl[1] = i32;
    pl[2] = u8;
    tup = tuple(s, pl, 3);
    arr8 = array(s, u8, 3);
    arr32 = array(s, i32, 3);

    tp = hdef_new(s, DK_TPARAM, sym(s, "T"), P, NULL);
    param = hty_new(s, HT_PARAM, P);
    param->def = tp;

    ops = hir_layout_ops(s);
    CHECK(ops != NULL);
    CHECK(ops->cx == s);
    CHECK(ops->kind != NULL && ops->prim != NULL && ops->elem != NULL);
    CHECK(ops->array_len != NULL && ops->nfields != NULL && ops->field != NULL);
    CHECK(ops->nvariants != NULL && ops->variant_payload != NULL);
    CHECK(ops->pragmas != NULL && ops->align_req != NULL);

    CHECK_EQ_INT(ops->kind(s, u8), LK_PRIM);
    CHECK_EQ_INT(ops->prim(s, u8), P_U8);
    CHECK_EQ_INT(ops->kind(s, mixed), LK_STRUCT);
    CHECK_EQ_INT(ops->nfields(s, mixed), 3);
    CHECK(ops->field(s, mixed, 0) == u8);
    CHECK(ops->field(s, mixed, 1) == i32);
    CHECK(ops->field(s, mixed, 2) == u8);
    CHECK_EQ_INT(ops->pragmas(s, mixed), 0);
    CHECK_EQ_U64(ops->align_req(s, mixed), 0);

    CHECK_EQ_INT(ops->pragmas(s, packed), LP_PACKED);
    CHECK_EQ_INT(ops->pragmas(s, aligned), LP_ALIGN);
    CHECK_EQ_U64(ops->align_req(s, aligned), 32);

    CHECK_EQ_INT(ops->kind(s, payload_enum), LK_ENUM);
    CHECK_EQ_INT(ops->nvariants(s, payload_enum), 3);
    CHECK(ops->variant_payload(s, payload_enum, 0) == NULL);
    CHECK(ops->variant_payload(s, payload_enum, 1) == i32);
    CHECK_EQ_INT(ops->kind(s, ops->variant_payload(s, payload_enum, 2)), LK_TUPLE);
    CHECK_EQ_INT(ops->nfields(s, ops->variant_payload(s, payload_enum, 2)), 2);

    CHECK_EQ_INT(ops->kind(s, tup), LK_TUPLE);
    CHECK_EQ_INT(ops->nfields(s, tup), 3);
    CHECK_EQ_INT(ops->kind(s, arr32), LK_ARRAY);
    CHECK(ops->elem(s, arr32) == i32);
    CHECK(ops->array_len(s, arr32, &sz));
    CHECK_EQ_U64(sz, 3);
    CHECK_EQ_INT(ops->kind(s, param), LK_OPAQUE);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, mixed, &sz), 0);
    CHECK_EQ_U64(sz, 12);
    CHECK_EQ_INT(hir_alignof(s, &u, P, mixed, &al), 0);
    CHECK_EQ_U64(al, 4);
    CHECK_EQ_INT(hir_offset_of(s, &u, P, mixed, sym(s, "b"), &off), 0);
    CHECK_EQ_U64(off, 4);
    CHECK_EQ_INT(hir_offset_of(s, &u, P, mixed, sym(s, "c"), &off), 0);
    CHECK_EQ_U64(off, 8);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, packed, &sz), 0);
    CHECK_EQ_U64(sz, 6);
    CHECK_EQ_INT(hir_alignof(s, &u, P, packed, &al), 0);
    CHECK_EQ_U64(al, 1);
    CHECK_EQ_INT(hir_offset_of(s, &u, P, packed, sym(s, "b"), &off), 0);
    CHECK_EQ_U64(off, 1);
    CHECK_EQ_INT(hir_offset_of(s, &u, P, packed, sym(s, "c"), &off), 0);
    CHECK_EQ_U64(off, 5);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, aligned, &sz), 0);
    CHECK_EQ_U64(sz, 32);
    CHECK_EQ_INT(hir_alignof(s, &u, P, aligned, &al), 0);
    CHECK_EQ_U64(al, 32);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, payload_enum, &sz), 0);
    CHECK_EQ_U64(sz, 24);
    CHECK_EQ_INT(hir_alignof(s, &u, P, payload_enum, &al), 0);
    CHECK_EQ_U64(al, 8);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, tup, &sz), 0);
    CHECK_EQ_U64(sz, 12);
    CHECK_EQ_INT(hir_offset_of(s, &u, P, tup, sym(s, "not a field"), &off), 1);
    CHECK_EQ_INT(last_code(s), 607);

    CHECK_EQ_INT(hir_sizeof(s, &u, P, arr8, &sz), 0);
    CHECK_EQ_U64(sz, 3);
    CHECK_EQ_INT(hir_sizeof(s, &u, P, arr32, &sz), 0);
    CHECK_EQ_U64(sz, 12);

    CHECK_EQ_INT(u.nlayouts, 15);
    CHECK_EQ_INT(u.layouts[0].kind, LC_SIZE);
    CHECK_EQ_U64(u.layouts[0].expect, 12);
    CHECK_EQ_INT(u.layouts[1].kind, LC_ALIGN);
    CHECK_EQ_U64(u.layouts[1].expect, 4);
    CHECK_EQ_INT(u.layouts[2].kind, LC_OFFSET);
    CHECK_EQ_U64(u.layouts[2].expect, 4);
    CHECK(u.layouts[0].what != NULL);
    CHECK(u.layouts[2].what != NULL && strstr(u.layouts[2].what, "Mixed.b") != NULL);
    for (uint32_t i = 0; i < u.nlayouts; i++) {
        CHECK_EQ_INT(u.layouts[i].id, i);
        CHECK(u.layouts[i].what != NULL);
    }

    {
        size_t before = diags_count(s->diags, SEV_ERROR);

        CHECK_EQ_INT(hir_sizeof(s, &u, P, param, &sz), 1);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), before + 1);
        CHECK_EQ_INT(last_code(s), 609);
        CHECK_EQ_INT(hir_alignof(s, &u, P, param, &al), 1);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), before + 2);
        CHECK_EQ_INT(last_code(s), 609);
        CHECK_EQ_INT(hir_offset_of(s, &u, P, param, sym(s, "x"), &off), 1);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), before + 3);
        CHECK_EQ_INT(last_code(s), 609);
    }

    sema_free(s);
    TEST_MAIN_END()
}
