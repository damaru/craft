#include "harness.h"
#include "lower/layout.h"
#include "sema/tcfg.h"

#include <stddef.h>
#include <stdint.h>

/* Host C structs whose layout the model must reproduce.  The compiler's own
   offsetof/sizeof/_Alignof are the oracle, so the cases stay correct on any
   ABI the test is built for. */
struct S1 { uint8_t a; uint32_t b; uint16_t c; };
struct S2 { uint8_t a; double b; uint8_t c; };
struct S3 { uint16_t a; uint8_t b; };
struct S4 { uint8_t a; uint64_t b; uint16_t c; uint8_t d; };
struct S5 { uint8_t a; void *p; void (*f)(void); };

struct __attribute__((packed)) P1 { uint8_t a; uint32_t b; uint16_t c; };
struct __attribute__((packed, aligned(8))) P2 { uint8_t a; uint32_t b; uint16_t c; };
struct __attribute__((aligned(16))) A1 { uint32_t a; uint8_t b; };

static void eq_layout(const Layout *l, uint64_t size, uint64_t align,
                      const uint64_t *offs, size_t n) {
    CHECK_EQ_U64(l->size, size);
    CHECK_EQ_U64(l->align, align);
    CHECK_EQ_U64(l->n, n);
    for (size_t i = 0; i < n; i++)
        CHECK_EQ_U64(l->off[i], offs[i]);
}

static void test_struct_c_rule(Arena *a) {
    LayoutModel m;
    TargetCfg t;

    tcfg_host(&t);
    layout_model_from(&t, &m);

    {
        SzAl it[3] = { { 1, 1 }, { 4, 4 }, { 2, 2 } };
        Layout l;
        uint64_t off[3] = { offsetof(struct S1, a), offsetof(struct S1, b),
                            offsetof(struct S1, c) };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ false, 0 }, a, &l));
        eq_layout(&l, sizeof(struct S1), _Alignof(struct S1), off, 3);
    }
    {
        SzAl it[3] = { { 1, 1 }, { 8, 8 }, { 1, 1 } };
        Layout l;
        uint64_t off[3] = { offsetof(struct S2, a), offsetof(struct S2, b),
                            offsetof(struct S2, c) };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ false, 0 }, a, &l));
        eq_layout(&l, sizeof(struct S2), _Alignof(struct S2), off, 3);
    }
    {
        SzAl it[2] = { { 2, 2 }, { 1, 1 } };
        Layout l;
        uint64_t off[2] = { offsetof(struct S3, a), offsetof(struct S3, b) };

        CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 0 }, a, &l));
        eq_layout(&l, sizeof(struct S3), _Alignof(struct S3), off, 2);
    }
    {
        SzAl it[4] = { { 1, 1 }, { 8, 8 }, { 2, 2 }, { 1, 1 } };
        Layout l;
        uint64_t off[4] = { offsetof(struct S4, a), offsetof(struct S4, b),
                            offsetof(struct S4, c), offsetof(struct S4, d) };

        CHECK(layout_struct(&m, it, 4, (LayoutAttr){ false, 0 }, a, &l));
        eq_layout(&l, sizeof(struct S4), _Alignof(struct S4), off, 4);
    }
    {
        SzAl it[3] = { { 1, 1 }, { m.p[LP_PTR].size, m.p[LP_PTR].align },
                       { m.p[LP_FNPTR].size, m.p[LP_FNPTR].align } };
        Layout l;
        uint64_t off[3] = { offsetof(struct S5, a), offsetof(struct S5, p),
                            offsetof(struct S5, f) };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ false, 0 }, a, &l));
        eq_layout(&l, sizeof(struct S5), _Alignof(struct S5), off, 3);
    }
}

static void test_struct_packed_align(Arena *a) {
    LayoutModel m;
    TargetCfg t;
    Layout l;

    tcfg_host(&t);
    layout_model_from(&t, &m);

    {
        SzAl it[3] = { { 1, 1 }, { 4, 4 }, { 2, 2 } };
        uint64_t off[3] = { offsetof(struct P1, a), offsetof(struct P1, b),
                            offsetof(struct P1, c) };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ true, 0 }, a, &l));
        eq_layout(&l, sizeof(struct P1), _Alignof(struct P1), off, 3);
    }
    {
        SzAl it[3] = { { 1, 1 }, { 4, 4 }, { 2, 2 } };
        uint64_t off[3] = { offsetof(struct P2, a), offsetof(struct P2, b),
                            offsetof(struct P2, c) };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ true, 8 }, a, &l));
        eq_layout(&l, sizeof(struct P2), _Alignof(struct P2), off, 3);
    }
    {
        SzAl it[2] = { { 4, 4 }, { 1, 1 } };
        uint64_t off[2] = { offsetof(struct A1, a), offsetof(struct A1, b) };

        CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 16 }, a, &l));
        eq_layout(&l, sizeof(struct A1), _Alignof(struct A1), off, 2);
    }

    /* align(N) raises the struct alignment, rounds the size and must be a
       power of two. */
    {
        SzAl it[2] = { { 4, 4 }, { 1, 1 } };

        CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 8 }, a, &l));
        CHECK_EQ_U64(l.size, 8);
        CHECK_EQ_U64(l.align, 8);
        CHECK(!layout_struct(&m, it, 2, (LayoutAttr){ false, 3 }, a, &l));
        CHECK(!layout_struct(&m, it, 2, (LayoutAttr){ false, 6 }, a, &l));
    }

    /* packed ignores field alignment but align(N) still applies. */
    {
        SzAl it[3] = { { 1, 4 }, { 1, 8 }, { 1, 2 } };

        CHECK(layout_struct(&m, it, 3, (LayoutAttr){ true, 16 }, a, &l));
        CHECK_EQ_U64(l.off[0], 0);
        CHECK_EQ_U64(l.off[1], 1);
        CHECK_EQ_U64(l.off[2], 2);
        CHECK_EQ_U64(l.size, 16);
        CHECK_EQ_U64(l.align, 16);
    }
}

static void test_struct_edges(Arena *a) {
    LayoutModel m;
    TargetCfg t;
    Layout l;
    SzAl bad[2] = { { 1, 0 }, { 4, 4 } };
    SzAl it[2] = { { 1, 1 }, { 4, 4 } };

    tcfg_host(&t);
    layout_model_from(&t, &m);

    /* Q68: the empty struct is one byte, alignment one, no offsets. */
    CHECK(layout_struct(&m, NULL, 0, (LayoutAttr){ false, 0 }, a, &l));
    CHECK_EQ_U64(l.size, 1);
    CHECK_EQ_U64(l.align, 1);
    CHECK_EQ_U64(l.n, 0);
    CHECK(l.off == NULL);

    /* Q68: [0]T is a one-byte placeholder of alignment one. */
    {
        SzAl z;

        CHECK(layout_array(&(SzAl){ 4, 4 }, 0, &z));
        CHECK_EQ_U64(z.size, 1);
        CHECK_EQ_U64(z.align, 1);
    }

    CHECK(!layout_struct(&m, bad, 2, (LayoutAttr){ false, 0 }, a, &l));
    CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 0 }, a, &l));
    CHECK_EQ_U64(l.size, 8);
    CHECK_EQ_U64(l.align, 4);
    CHECK_EQ_U64(l.off[0], 0);
    CHECK_EQ_U64(l.off[1], 4);

    /* A natural field list keeps its own maximum alignment. */
    {
        SzAl wide[2] = { { 8, 8 }, { 1, 1 } };

        CHECK(layout_struct(&m, wide, 2, (LayoutAttr){ false, 0 }, a, &l));
        CHECK_EQ_U64(l.size, 16);
        CHECK_EQ_U64(l.align, 8);
    }
}

static void test_array(Arena *a) {
    SzAl out;

    (void)a;
    CHECK(layout_array(&(SzAl){ 4, 4 }, 3, &out));
    CHECK_EQ_U64(out.size, 12);
    CHECK_EQ_U64(out.align, 4);

    CHECK(layout_array(&(SzAl){ 2, 2 }, 5, &out));
    CHECK_EQ_U64(out.size, 10);
    CHECK_EQ_U64(out.align, 2);

    CHECK(layout_array(&(SzAl){ 1, 1 }, 7, &out));
    CHECK_EQ_U64(out.size, 7);
    CHECK_EQ_U64(out.align, 1);

    CHECK(!layout_array(NULL, 2, &out));
    CHECK(!layout_array(&(SzAl){ 0, 1 }, 2, &out));
    CHECK(!layout_array(&(SzAl){ 1, 0 }, 2, &out));
    CHECK(!layout_array(&(SzAl){ 8, 8 }, UINT64_MAX / 4, &out));

    /* 3.4f: SzAl holds uint32_t, so a 64-bit product that does not fit must be
       refused instead of narrowed.  4 * 2^30 is 2^32 exactly. */
    CHECK(!layout_array(&(SzAl){ 4, 4 }, UINT64_C(1) << 30, &out));
    /* and the boundary that only rounds over: 4 * (2^32-1)/4 is 4294967292,
       which round_up to alignment 4 turns into 4294967296. */
    CHECK(!layout_array(&(SzAl){ 4, 4 }, (UINT64_C(1) << 32) / 4, &out));
    /* the largest one that does fit stays accepted */
    CHECK(layout_array(&(SzAl){ 4, 4 }, (UINT64_C(1) << 32) / 4 - 1, &out));
    CHECK_EQ_U64(out.size, UINT64_C(4294967292));
    CHECK_EQ_U64(out.align, 4);
}

static void test_vec_mask(void) {
    SzAl out;

    CHECK(layout_vec(&(SzAl){ 4, 4 }, 4, false, 0, &out));
    CHECK_EQ_U64(out.size, 16);
    CHECK_EQ_U64(out.align, 4);

    CHECK(layout_vec(&(SzAl){ 4, 4 }, 4, true, 16, &out));
    CHECK_EQ_U64(out.size, 16);
    CHECK_EQ_U64(out.align, 16);

    CHECK(layout_vec(&(SzAl){ 1, 1 }, 16, true, 16, &out));
    CHECK_EQ_U64(out.size, 16);
    CHECK_EQ_U64(out.align, 16);

    CHECK(layout_vec(&(SzAl){ 8, 8 }, 2, false, 0, &out));
    CHECK_EQ_U64(out.size, 16);
    CHECK_EQ_U64(out.align, 8);

    CHECK(!layout_vec(NULL, 4, false, 0, &out));
    CHECK(!layout_vec(&(SzAl){ 0, 1 }, 4, false, 0, &out));
    CHECK(!layout_vec(&(SzAl){ 4, 0 }, 4, false, 0, &out));
    CHECK(!layout_vec(&(SzAl){ 4, 4 }, 0, false, 0, &out));
    CHECK(!layout_vec(&(SzAl){ 4, 4 }, 4, true, 0, &out));
    CHECK(!layout_vec(&(SzAl){ 0xffffffffu, 1 }, 2, false, 0, &out));

    CHECK(layout_mask(1, &out));
    CHECK_EQ_U64(out.size, 1);
    CHECK_EQ_U64(out.align, 1);

    CHECK(layout_mask(4, &out));
    CHECK_EQ_U64(out.size, 4);
    CHECK_EQ_U64(out.align, 1);

    CHECK(layout_mask(16, &out));
    CHECK_EQ_U64(out.size, 16);
    CHECK_EQ_U64(out.align, 1);

    CHECK(!layout_mask(0, &out));
    CHECK(!layout_mask(1, NULL));
}

static void test_enum_tag(Arena *a) {
    LayoutModel m;
    TargetCfg t;
    Layout *void_pl = arena_alloc(a, 65537 * sizeof *void_pl);
    Layout l;

    CHECK(void_pl != NULL);

    tcfg_host(&t);
    layout_model_from(&t, &m);

    /* Q50: u8 up to 256 variants, u16 up to 65536, u32 above. */
    CHECK(layout_enum(&m, 1, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I8].size);
    CHECK_EQ_U64(l.align, m.p[LP_I8].align);
    CHECK_EQ_U64(l.n, 1);
    CHECK_EQ_U64(l.off[0], 0);

    CHECK(layout_enum(&m, 256, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I8].size);

    CHECK(layout_enum(&m, 257, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I16].size);
    CHECK_EQ_U64(l.align, m.p[LP_I16].align);

    CHECK(layout_enum(&m, 65536, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I16].size);

    CHECK(layout_enum(&m, 65537, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I32].size);

    /* A payloadless enum is just its tag; void payloads add no union. */
    CHECK(layout_enum(&m, 4, NULL, void_pl, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_I8].size);
    CHECK_EQ_U64(l.n, 1);

    /* Q200: an explicit underlying SzAl overrides the count rule. */
    {
        SzAl tag[1] = { { 4, 4 } };

        CHECK(layout_enum(&m, 5, tag, void_pl, a, &l));
        CHECK_EQ_U64(l.size, 4);
        CHECK_EQ_U64(l.align, 4);
        CHECK_EQ_U64(l.n, 1);
    }
    {
        SzAl tag[1] = { { 2, 2 } };

        CHECK(layout_enum(&m, 300, tag, void_pl, a, &l));
        CHECK_EQ_U64(l.size, 2);
        CHECK_EQ_U64(l.align, 2);
    }
    {
        SzAl tag[1] = { { 1, 1 } };

        CHECK(layout_enum(&m, 300, tag, void_pl, a, &l));
        CHECK_EQ_U64(l.size, 1);
        CHECK_EQ_U64(l.align, 1);
    }

    /* 3.4f: the payload size is rounded up to its alignment before it is
       stored in a uint32_t, so the guard has to run after the round_up or a
       psize just below the limit narrows to 0. */
    {
        SzAl tag[1] = { { 1, 1 } };
        Layout pl[1];

        pl[0].size = UINT64_C(0xFFFFFFFC);      /* 2^32 - 4 */
        pl[0].align = 8;                        /* rounds to 2^32 */
        pl[0].off = NULL;
        pl[0].n = 0;
        CHECK(!layout_enum(&m, 1, tag, pl, a, &l));

        pl[0].size = UINT64_C(0xFFFFFFF8);      /* 2^32 - 8, already aligned */
        pl[0].align = 8;
        /* The union member fits; the enum's own size is a uint64_t Layout, so
           tag + payload may legitimately exceed 32 bits. */
        CHECK(layout_enum(&m, 1, tag, pl, a, &l));
        CHECK_EQ_U64(l.size, UINT64_C(0x100000000));
    }

    /* Invalid explicit or inferred tags. */
    {
        SzAl tag[1] = { { 0, 1 } };

        CHECK(!layout_enum(&m, 2, tag, void_pl, a, &l));
        CHECK(!layout_enum(&m, 2, NULL, NULL, a, &l));
        CHECK(!layout_enum(NULL, 2, NULL, void_pl, a, &l));
    }
}

static void test_enum_payload(Arena *a) {
    LayoutModel m;
    TargetCfg t;
    Layout l;

    tcfg_host(&t);
    layout_model_from(&t, &m);

    /* One 8-byte, 8-aligned payload: tag at 0, payload at the next multiple
       of its alignment. */
    {
        Layout pl[1] = { { 8, 8, NULL, 0 } };

        CHECK(layout_enum(&m, 1, NULL, pl, a, &l));
        CHECK_EQ_U64(l.n, 2);
        CHECK_EQ_U64(l.off[0], 0);
        CHECK_EQ_U64(l.off[1], 8);
        CHECK_EQ_U64(l.size, 16);
        CHECK_EQ_U64(l.align, 8);
    }

    /* The largest, most aligned payload wins the union. */
    {
        Layout pl[3] = { { 4, 4, NULL, 0 }, { 8, 8, NULL, 0 }, { 2, 2, NULL, 0 } };

        CHECK(layout_enum(&m, 3, NULL, pl, a, &l));
        CHECK_EQ_U64(l.n, 2);
        CHECK_EQ_U64(l.off[1], 8);
        CHECK_EQ_U64(l.size, 16);
        CHECK_EQ_U64(l.align, 8);
    }

    /* Explicit tag with a payload: 4-byte tag, 8-aligned payload. */
    {
        SzAl tag[1] = { { 4, 4 } };
        Layout pl[1] = { { 8, 8, NULL, 0 } };

        CHECK(layout_enum(&m, 1, tag, pl, a, &l));
        CHECK_EQ_U64(l.off[0], 0);
        CHECK_EQ_U64(l.off[1], 8);
        CHECK_EQ_U64(l.size, 16);
        CHECK_EQ_U64(l.align, 8);
    }

    /* A zero-size payload is skipped, so the tag dictates the layout. */
    {
        Layout pl[2] = { { 0, 0, NULL, 0 }, { 2, 2, NULL, 0 } };

        CHECK(layout_enum(&m, 2, NULL, pl, a, &l));
        CHECK_EQ_U64(l.n, 2);
        CHECK_EQ_U64(l.off[1], 2);
        CHECK_EQ_U64(l.size, 4);
        CHECK_EQ_U64(l.align, 2);
    }

    {
        Layout pl[1] = { { 4, 0, NULL, 0 } };

        CHECK(!layout_enum(&m, 1, NULL, pl, a, &l));
    }
}

static void test_model_prim(const LayoutModel *m) {
    CHECK_EQ_U64(m->p[LP_I8].size, 1);
    CHECK_EQ_U64(m->p[LP_I16].size, 2);
    CHECK_EQ_U64(m->p[LP_I32].size, 4);
    CHECK_EQ_U64(m->p[LP_I64].size, 8);
    CHECK_EQ_U64(m->p[LP_F32].size, 4);
    CHECK_EQ_U64(m->p[LP_F64].size, 8);
    CHECK_EQ_U64(m->p[LP_BOOL].size, 1);
    CHECK_EQ_U64(m->p[LP_CHAR].size, 4);
    CHECK_EQ_U64(m->p[LP_PTR].size, sizeof(void *));
    CHECK_EQ_U64(m->p[LP_PTR].align, _Alignof(void *));
    CHECK_EQ_U64(m->p[LP_FNPTR].size, sizeof(void (*)(void)));
    CHECK_EQ_U64(m->p[LP_FNPTR].align, _Alignof(void (*)(void)));
    CHECK_EQ_U64(m->p[LP_USIZE].size, sizeof(size_t));
    CHECK_EQ_U64(m->p[LP_ISIZE].size, sizeof(ptrdiff_t));
}

static void test_pointer_sizes(Arena *a) {
    LayoutModel m;
    TargetCfg t;

    tcfg_host(&t);
    layout_model_from(&t, &m);
    test_model_prim(&m);

    {
        SzAl it[2] = { { 4, 4 }, { m.p[LP_PTR].size, m.p[LP_PTR].align } };
        Layout l;

        CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 0 }, a, &l));
        CHECK_EQ_U64(l.align, m.p[LP_PTR].align);
        CHECK_EQ_U64(l.off[1], l.align);
        CHECK_EQ_U64(l.size, l.align + m.p[LP_PTR].size);
    }

    /* A 32-bit target model shrinks ptr/fnptr/usize/isize/c_long alike. */
    CHECK_EQ_INT(tcfg_set(&t, "size-ptr", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "align-ptr", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "size-fnptr", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "align-fnptr", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "size-usize", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "align-usize", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "size-isize", "4"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "align-isize", "4"), 0);
    layout_model_from(&t, &m);

    CHECK_EQ_U64(m.p[LP_PTR].size, 4);
    CHECK_EQ_U64(m.p[LP_PTR].align, 4);
    CHECK_EQ_U64(m.p[LP_FNPTR].size, 4);
    CHECK_EQ_U64(m.p[LP_FNPTR].align, 4);
    CHECK_EQ_U64(m.p[LP_USIZE].size, 4);
    CHECK_EQ_U64(m.p[LP_ISIZE].size, 4);

    {
        SzAl it[2] = { { 1, 1 }, { m.p[LP_PTR].size, m.p[LP_PTR].align } };
        Layout l;

        CHECK(layout_struct(&m, it, 2, (LayoutAttr){ false, 0 }, a, &l));
        CHECK_EQ_U64(l.align, 4);
        CHECK_EQ_U64(l.off[1], 4);
        CHECK_EQ_U64(l.size, 8);
    }
}

typedef struct FakeTy {
    LayoutKind kind;
    PrimKind prim;
    const struct FakeTy *elem;
    uint64_t len;
    uint32_t nvariants;
    bool owned_closure;
} FakeTy;

static LayoutKind fk_kind(void *cx, const void *ty) { (void)cx; return ((const FakeTy *)ty)->kind; }
static PrimKind fk_prim(void *cx, const void *ty) { (void)cx; return ((const FakeTy *)ty)->prim; }
static const void *fk_elem(void *cx, const void *ty) { (void)cx; return ((const FakeTy *)ty)->elem; }
static bool fk_len(void *cx, const void *ty, uint64_t *out) {
    (void)cx; *out = ((const FakeTy *)ty)->len; return ((const FakeTy *)ty)->len != 0;
}
static uint32_t fk_nv(void *cx, const void *ty) { (void)cx; return ((const FakeTy *)ty)->nvariants; }
static const void *fk_vp(void *cx, const void *ty, uint32_t v) { (void)cx; (void)ty; (void)v; return NULL; }
static bool fk_cl_owned(void *cx, const void *ty) { (void)cx; return ((const FakeTy *)ty)->owned_closure; }

static void test_layout_type_extensions(Arena *a) {
    LayoutModel m;
    TargetCfg t;
    LayoutTypeOps ops;
    Layout l;
    FakeTy f32_ty = { LK_PRIM, P_F32, NULL, 0, 0, false };
    FakeTy vec_ty = { LK_VEC, P_VOID, &f32_ty, 4, 0, false };
    FakeTy mask_ty = { LK_MASK, P_VOID, NULL, 8, 0, false };
    FakeTy cl_stack = { LK_CLOSURE, P_VOID, NULL, 0, 0, false };
    FakeTy cl_own = { LK_CLOSURE, P_VOID, NULL, 0, 0, true };
    FakeTy plain_enum = { LK_ENUM, P_VOID, NULL, 0, 2, false };
    FakeTy under_enum = { LK_ENUM, P_U16, NULL, 0, 2, false };

    tcfg_host(&t);
    layout_model_from(&t, &m);
    memset(&ops, 0, sizeof ops);
    ops.kind = fk_kind;
    ops.prim = fk_prim;
    ops.elem = fk_elem;
    ops.array_len = fk_len;
    ops.nvariants = fk_nv;
    ops.variant_payload = fk_vp;
    ops.closure_owned = fk_cl_owned;

    CHECK(layout_type(&m, &ops, &vec_ty, a, &l));
    CHECK_EQ_U64(l.size, 16);
    CHECK_EQ_U64(l.align, 4);

    CHECK(layout_type(&m, &ops, &mask_ty, a, &l));
    CHECK_EQ_U64(l.size, 8);
    CHECK_EQ_U64(l.align, 1);

    CHECK(layout_type(&m, &ops, &cl_stack, a, &l));
    CHECK_EQ_U64(l.size, 2 * m.p[LP_PTR].size);
    CHECK_EQ_U64(l.align, m.p[LP_PTR].align);

    CHECK(layout_type(&m, &ops, &cl_own, a, &l));
    CHECK_EQ_U64(l.size, 3 * m.p[LP_PTR].size);
    CHECK_EQ_U64(l.align, m.p[LP_PTR].align);

    CHECK(layout_type(&m, &ops, &plain_enum, a, &l));
    CHECK_EQ_U64(l.size, m.p[LP_C_INT].size);
    CHECK_EQ_U64(l.align, m.p[LP_C_INT].align);

    CHECK(layout_type(&m, &ops, &under_enum, a, &l));
    CHECK_EQ_U64(l.size, 2);
    CHECK_EQ_U64(l.align, 2);
}

int main(void) {
    Arena *a = arena_new();

    test_struct_c_rule(a);
    test_struct_packed_align(a);
    test_struct_edges(a);
    test_array(a);
    test_vec_mask();
    test_enum_tag(a);
    test_enum_payload(a);
    test_pointer_sizes(a);
    test_layout_type_extensions(a);

    arena_free(a);
    TEST_MAIN_END()
}
