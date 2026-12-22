#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "lower/cint.h"
#include "lower/cwriter.h"
#include "lower/ctype.h"
#include "sema/tcfg.h"
#include "tyfix.h"

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static int count(const char *hay, const char *needle) {
    const char *p = hay;
    int n = 0;
    size_t k = strlen(needle);

    while ((p = strstr(p, needle)) != NULL) {
        n++;
        p += k;
    }
    return n;
}

static void eq(Cw *w, const Type *t, const char *want) {
    const char *got = ctype_of(w, t);

    if (got == NULL) {
        fprintf(stderr, "%s: ctype_of returned NULL, want \"%s\"\n", __FILE__, want);
        sc_fails++;
        return;
    }
    if (strcmp(got, want) != 0)
        fprintf(stderr, "%s: ctype_of\n  got  %s\n  want %s\n", __FILE__, got, want);
    CHECK_EQ_STR(got, want);
}

static void eqd(Cw *w, const Type *t, const char *name, const char *want) {
    const char *got = ctype_of_decl(w, t, name);

    if (got == NULL) {
        fprintf(stderr, "%s: ctype_of_decl returned NULL, want \"%s\"\n", __FILE__, want);
        sc_fails++;
        return;
    }
    if (strcmp(got, want) != 0)
        fprintf(stderr, "%s: ctype_of_decl\n  got  %s\n  want %s\n", __FILE__, got, want);
    CHECK_EQ_STR(got, want);
}

static void test_primitives(Cw *w, TyFix *f) {
    static const struct { PrimKind k; const char *c; } map[] = {
        { P_I8, "int8_t" }, { P_I16, "int16_t" }, { P_I32, "int32_t" }, { P_I64, "int64_t" },
        { P_U8, "uint8_t" }, { P_U16, "uint16_t" }, { P_U32, "uint32_t" }, { P_U64, "uint64_t" },
        { P_ISIZE, "ptrdiff_t" }, { P_USIZE, "size_t" },
        { P_C_CHAR, "char" }, { P_C_SCHAR, "signed char" }, { P_C_UCHAR, "unsigned char" },
        { P_C_SHORT, "short" }, { P_C_USHORT, "unsigned short" },
        { P_C_INT, "int" }, { P_C_UINT, "unsigned int" },
        { P_C_LONG, "long" }, { P_C_ULONG, "unsigned long" },
        { P_C_LLONG, "long long" }, { P_C_ULLONG, "unsigned long long" },
        { P_C_SSIZE, "ssize_t" },
        { P_F32, "float" }, { P_F64, "double" }, { P_BOOL, "bool" },
        { P_CHAR, "uint32_t" }, { P_VOID, "void" },
    };
    size_t i;

    for (i = 0; i < sizeof map / sizeof map[0]; i++)
        eq(w, f->prim[map[i].k], map[i].c);
}

static void test_pointers(Cw *w, TyFix *f) {
    const Region *r = region_elided(f->tc);

    eq(w, f->ptr_i32, "int32_t *");
    eq(w, f->ptr_const_i32, "const int32_t *");
    eq(w, ty_ref(f->tc, r, f->prim[P_I32]), "int32_t *");
    eq(w, ty_mut(f->tc, r, f->prim[P_I32]), "int32_t *");
    eq(w, ty_own(f->tc, f->prim[P_I32]), "int32_t *");
    eq(w, ty_gc(f->tc, f->prim[P_I32]), "int32_t *");
    eq(w, f->str, "sc_str");
}

static void test_declarators(Cw *w, TyFix *f) {
    const Type *params[2];
    const Type *fn;

    eqd(w, f->array_i32_4, "a", "int32_t a[4]");
    eq(w, f->array_i32_4, "int32_t [4]");

    params[0] = f->prim[P_I32];
    params[1] = f->prim[P_F64];
    fn = ty_fn(f->tc, params, 2, f->prim[P_I32], 0);
    eqd(w, fn, "f", "int32_t (*f)(int32_t, double)");
    eq(w, fn, "int32_t (*)(int32_t, double)");

    eqd(w, f->tuple_i32_str, "t", "struct { int32_t f0; sc_str f1; } t");
    eq(w, f->tuple_i32_str, "struct { int32_t f0; sc_str f1; }");
}

/* n10a: every composite element kind must produce a valid C declarator when
   wrapped in an array, and the array declarator must keep the C precedence
   (the array binds to the name before the function pointer's (*)). */
static void test_array_declarators(Cw *w, TyFix *f) {
    const Type *inner, *outer, *params[2], *fn, *arr_fn, *arr_struct, *arr_tuple;

    inner = ty_array(f->tc, f->prim[P_I32], cterm_val(f->tc, 4));
    outer = ty_array(f->tc, inner, cterm_val(f->tc, 2));
    eqd(w, outer, "a", "int32_t a[2][4]");
    eq(w, outer, "int32_t [2][4]");

    params[0] = f->prim[P_I32];
    params[1] = f->prim[P_F64];
    fn = ty_fn(f->tc, params, 2, f->prim[P_I32], 0);
    arr_fn = ty_array(f->tc, fn, cterm_val(f->tc, 2));
    eqd(w, arr_fn, "a", "int32_t (*a[2])(int32_t, double)");

    arr_struct = ty_array(f->tc, f->point, cterm_val(f->tc, 3));
    eqd(w, arr_struct, "a", "sc_U1tU5craftT5Point a[3]");

    arr_tuple = ty_array(f->tc, f->tuple_i32_str, cterm_val(f->tc, 2));
    eqd(w, arr_tuple, "a", "struct { int32_t f0; sc_str f1; } a[2]");
}

/* Q68 / §4.3: `[0]T` is a one-byte object with alignment 1, and C99 has no
   zero-length array, so the element type takes no part in the declarator. */
static void test_zero_array(Cw *w, TyFix *f) {
    const Type *zero = ty_array(f->tc, f->prim[P_I32], cterm_val(f->tc, 0));

    eqd(w, zero, "a", "uint8_t a[1]");
    eqd(w, ty_array(f->tc, zero, cterm_val(f->tc, 2)), "a", "uint8_t a[2][1]");
    eqd(w, ty_ptr(f->tc, zero), "p", "uint8_t (*p)[1]");
}

/* LH-H8: TY_CONST qualifies the object its element declarator names.  With a
   pointer in the declarator that object is the pointer, so the qualifier goes
   after the star (`int32_t * const *` for a pointer to a const pointer), not
   on the base specifier — `const int32_t **` is a different type, a pointer to
   pointer to const int, which C accepts silently. */
static void test_const_placement(Cw *w, TyFix *f) {
    const Type *cp = ty_const(f->tc, f->ptr_i32);         /* const(ptr(i32))    */
    const Type *pp = ty_ptr(f->tc, f->ptr_i32);           /* ptr(ptr(i32))      */
    const Type *cpp = ty_const(f->tc, pp);                /* const(ptr(ptr))    */
    const Type *pcp = ty_ptr(f->tc, cp);                  /* ptr(const(ptr))    */
    const Type *carr = ty_const(f->tc, f->array_i32_4);   /* const([4]i32)      */

    /* ptr(const(i32)): no star to attach to, the base takes the qualifier */
    eqd(w, f->ptr_const_i32, "p", "const int32_t *p");
    /* const(ptr(i32)): the pointer itself is const */
    eqd(w, cp, "p", "int32_t * const p");
    CHECK_EQ_STR(ctype_of(w, cp), "int32_t * const");
    /* ptr(const(ptr(i32))): pointer to a const pointer */
    eqd(w, pcp, "p", "int32_t * const *p");
    CHECK_EQ_STR(ctype_of(w, pcp), "int32_t * const *");
    /* const(ptr(ptr(i32))): the outer pointer is const, at the right-most star */
    eqd(w, cpp, "p", "int32_t ** const p");
    /* const([4]i32): the qualifier stays on the base specifier */
    eqd(w, carr, "p", "const int32_t p[4]");
    /* ptr(const([4]i32)): pointer to an array of const int */
    eqd(w, ty_ptr(f->tc, carr), "p", "const int32_t (*p)[4]");
    /* and an array of const pointees keeps the qualifier on the base */
    eqd(w, ty_array(f->tc, f->ptr_const_i32, cterm_val(f->tc, 3)), "a",
        "const int32_t *a[3]");
}

/* n10a: nested slice types get a deterministic, distinct typedef name and
   exactly one definition each. */
static void test_slice_nested(Cw *w, TyFix *f) {
    const Type *arr, *s_arr, *s_ptr, *s_adt;
    char *out;

    arr = ty_array(f->tc, f->prim[P_I32], cterm_val(f->tc, 4));
    s_arr = ty_slice(f->tc, region_elided(f->tc), arr, false);
    s_ptr = ty_slice(f->tc, region_elided(f->tc), f->ptr_i32, false);
    s_adt = ty_slice(f->tc, region_elided(f->tc), f->point, false);
    CHECK_EQ_STR(ctype_of(w, s_arr), "sc_slice_arr4_i32");
    CHECK_EQ_STR(ctype_of(w, s_ptr), "sc_slice_ptr_i32");
    CHECK_EQ_STR(ctype_of(w, s_adt), "sc_slice_sc_U1tU5craftT5Point");
    (void)ctype_of(w, s_arr);
    out = render(w);
    CHECK_EQ_INT(count(out,
        "typedef struct { int32_t (*ptr)[4]; size_t len; } sc_slice_arr4_i32;\n"), 1);
    CHECK_EQ_INT(count(out,
        "typedef struct { int32_t **ptr; size_t len; } sc_slice_ptr_i32;\n"), 1);
    free(out);
}

/* n10a: a tuple that cannot be written inline gets a named typedef, emitted
   once from its element types. */
static void test_tuple_typedef(Cw *w, TyFix *f) {
    const char *a = ctype_tuple_typedef(w, f->tuple_i32_str);
    char *out;

    CHECK_EQ_STR(a, "sc_tuple_2_i32_str");
    CHECK_EQ_STR(ctype_tuple_typedef(w, f->tuple_i32_str), "sc_tuple_2_i32_str");
    CHECK(ctype_tuple_typedef(w, f->point) == NULL);
    out = render(w);
    CHECK_EQ_INT(count(out,
        "typedef struct { int32_t f0; sc_str f1; } sc_tuple_2_i32_str;\n"), 1);
    free(out);
}

static void test_aggregate(Cw *w, TyFix *f) {
    eq(w, f->point, "sc_U1tU5craftT5Point");
}

static void test_slice_dedupe(Cw *w, TyFix *f) {
    const char *a = ctype_of(w, f->slice_i32);
    const char *b = ctype_of(w, f->slice_mut_i32);
    char *out;

    CHECK_EQ_STR(a, "sc_slice_i32");
    CHECK_EQ_STR(b, "sc_slice_i32");

    out = render(w);
    CHECK_EQ_INT(count(out,
        "typedef struct { int32_t *ptr; size_t len; } sc_slice_i32;\n"), 1);
    free(out);
}

static void test_layout_checks(Cw *w, TyFix *f) {
    const LayoutChk *chks;
    size_t n = 0, i;
    int size = 0, align = 0, off = 0;

    ctype_layout_checks(w, f->point, "sc_U1tU5craftT5Point");
    chks = cw_checks(w, &n);
    CHECK(n >= 4);
    for (i = 0; i < n; i++) {
        CHECK(chks[i].c_expr != NULL && chks[i].c_expr[0] != 0);
        if (chks[i].kind == LC_SIZE)
            size++;
        else if (chks[i].kind == LC_ALIGN)
            align++;
        else if (chks[i].kind == LC_OFFSET)
            off++;
    }
    CHECK_EQ_INT(size, 1);
    CHECK_EQ_INT(align, 1);
    CHECK_EQ_INT(off, 2);

    for (i = 0; i < n; i++) {
        if (chks[i].kind == LC_SIZE)
            CHECK(strstr(chks[i].c_expr, "sizeof(sc_U1tU5craftT5Point)") != NULL);
        if (chks[i].kind == LC_ALIGN)
            CHECK(strstr(chks[i].c_expr, "SC_ALIGNOF(sc_U1tU5craftT5Point)") != NULL);
        if (chks[i].kind == LC_OFFSET)
            CHECK(strstr(chks[i].c_expr, "offsetof(sc_U1tU5craftT5Point, ") != NULL);
    }
}

int main(void) {
    Arena *a = arena_new();
    TyFix f;
    Cw *w;
    LayoutModel m;
    TargetCfg t;

    tcfg_host(&t);
    layout_model_from(&t, &m);
    tyfix_new(&f);
    w = cw_new(a, NULL, "t.craft", false);
    ctype_bind(w, f.tc, "t.craft");
    cw_set_model(w, &m);

    test_primitives(w, &f);
    test_pointers(w, &f);
    test_declarators(w, &f);
    test_aggregate(w, &f);
    test_slice_dedupe(w, &f);
    test_layout_checks(w, &f);
    test_array_declarators(w, &f);
    test_slice_nested(w, &f);
    test_tuple_typedef(w, &f);
    test_zero_array(w, &f);
    test_const_placement(w, &f);

    tyfix_free(&f);
    arena_free(a);
    TEST_MAIN_END()
}
