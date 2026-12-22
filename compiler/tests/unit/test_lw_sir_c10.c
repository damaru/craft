#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "check/check.h"
#include "lower/ctype.h"
#include "lower/mono.h"
#include "lower/mono_int.h"
#include "sema/types.h"
#include "tyfix.h"

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static const char *has(const char *hay, const char *needle) {
    const char *p = strstr(hay, needle);

    if (p == NULL) {
        fprintf(stderr, "missing text: %s\n", needle);
        sc_fails++;
    }
    return p;
}

static void test_mono(void) {
    Arena *a = arena_new();
    TyFix f;
    CheckCx cx;
    LowerOpts o;
    Mono *m;
    Interner *in;
    HirDef d1, d2;
    Sym sf;
    const Type *targs[2];
    const ConstTerm *cargs[2];
    ConstTerm c3, c5;
    const Inst *i1, *i2, *i3, *i4, *i5;
    const Type *param;
    TyFixDecl *pd;
    ConstTerm c4;

    tyfix_new(&f);
    in = intern_new();
    memset(&cx, 0, sizeof cx);
    cx.tc = f.tc;
    memset(&o, 0, sizeof o);
    o.chk = &cx;
    m = mono_new(a, &o);
    CHECK(m != NULL);

    sf = intern(in, "f", 1);
    memset(&d1, 0, sizeof d1);
    d1.kind = DK_FN;
    d1.name = sf;
    memset(&d2, 0, sizeof d2);
    d2.kind = DK_FN;
    d2.name = intern(in, "g", 1);

    targs[0] = f.prim[P_I32];
    i1 = mono_request(m, &d1, targs, 1, NULL, 0);
    i2 = mono_request(m, &d1, targs, 1, NULL, 0);
    CHECK(i1 != NULL && i1 == i2);
    targs[0] = f.str;
    i3 = mono_request(m, &d1, targs, 1, NULL, 0);
    CHECK(i3 != NULL && i3 != i1);

    memset(&c3, 0, sizeof c3);
    c3.k = CONST_VAL;
    c3.val = 3;
    memset(&c5, 0, sizeof c5);
    c5.k = CONST_VAL;
    c5.val = 5;
    cargs[0] = &c3;
    i4 = mono_request(m, &d1, NULL, 0, cargs, 1);
    cargs[0] = &c3;
    i5 = mono_request(m, &d1, NULL, 0, cargs, 1);
    CHECK(i4 != NULL && i4 == i5);
    cargs[0] = &c5;
    CHECK(mono_request(m, &d1, NULL, 0, cargs, 1) != i4);
    CHECK(mono_request(m, &d2, targs, 1, NULL, 0) != NULL);

    /* FIFO worklist and current instance. */
    CHECK(mono_next(m) == i1);
    CHECK(mono_current(m) == i1);
    CHECK(mono_next(m) == i3);
    CHECK(mono_next(m) == i4);
    CHECK(mono_next(m) != NULL);
    CHECK(mono_next(m) != NULL);
    CHECK(mono_next(m) == NULL);
    CHECK(mono_current(m) == NULL);

    /* mono_ty substitutes type and const parameters. */
    pd = tyfix_decl(&f, "Box", ADF_STRUCT);
    param = ty_param(f.tc, pd, 0);
    memset(&c4, 0, sizeof c4);
    c4.k = CONST_VAL;
    c4.val = 4;
    targs[0] = f.prim[P_I32];
    cargs[0] = &c4;
    {
        const Inst *ci = mono_request(m, &d1, targs, 1, cargs, 1);

        mono_set_current(m, ci);
        CHECK(mono_ty(m, param) == f.prim[P_I32]);
        CHECK(mono_ty(m, f.ptr_i32) == f.ptr_i32);
        CHECK(mono_ty(m, NULL) == NULL);
    }
    tyfix_free(&f);
    intern_free(in);
    arena_free(a);
}

static void test_ctype_basics(void) {
    Arena *a = arena_new();
    TyFix f;
    Cw *w;
    LayoutModel lm;
    TargetCfg tc;
    const Type *params[2], *fn;
    const char *n, *d;
    char *out;
    TyFixDecl *pd;
    const Type *pt;

    tcfg_host(&tc);
    layout_model_from(&tc, &lm);
    tyfix_new(&f);
    w = cw_new(a, NULL, "t.craft", false);
    ctype_bind(w, f.tc, "t.craft");
    cw_set_model(w, &lm);

    CHECK_EQ_STR(cty_name(w, f.prim[P_I32]), "int32_t");
    CHECK_EQ_STR(cty_name(w, f.ptr_const_i32), "const int32_t *");
    CHECK_EQ_STR(cty_name(w, ty_ref(f.tc, region_elided(f.tc), f.prim[P_I32])), "const int32_t *");
    CHECK_EQ_STR(cty_name(w, ty_mut(f.tc, region_elided(f.tc), f.prim[P_I32])), "int32_t *");
    CHECK_EQ_STR(cty_name(w, ty_own(f.tc, f.prim[P_I32])), "int32_t *");
    CHECK_EQ_STR(cty_name(w, f.str), "sc_str");

    params[0] = f.prim[P_I32];
    params[1] = f.prim[P_F64];
    fn = ty_fn(f.tc, params, 2, f.prim[P_I32], 0);
    d = cty_decl(w, fn, "f");
    CHECK_EQ_STR(d, "int32_t (*f)(int32_t, double)");

    n = cty_name(w, f.array_i32_4);
    CHECK_EQ_STR(n, "sc_H5arrayGP3i32C4E");
    out = render(w);
    has(out, "typedef struct sc_H5arrayGP3i32C4E { int32_t a[4]; } sc_H5arrayGP3i32C4E;");
    free(out);

    n = cty_name(w, ty_array(f.tc, f.prim[P_I32], cterm_val(f.tc, 0)));
    CHECK_EQ_STR(n, "sc_H5arrayGP3i32C0E");
    out = render(w);
    has(out, "typedef struct sc_H5arrayGP3i32C0E { uint8_t _dummy; } sc_H5arrayGP3i32C0E;");
    free(out);

    n = cty_name(w, f.slice_i32);
    CHECK_EQ_STR(n, "sc_H5sliceGP3i32E");
    CHECK_EQ_STR(cty_name(w, f.slice_mut_i32), n);
    out = render(w);
    has(out, "typedef struct sc_H5sliceGP3i32E { int32_t *ptr; size_t len; } sc_H5sliceGP3i32E;");
    free(out);

    n = cty_name(w, f.tuple_i32_str);
    CHECK_EQ_STR(n, "sc_H5tupleGP3i32P3strE");
    out = render(w);
    has(out, "typedef struct sc_H5tupleGP3i32P3strE {");
    has(out, "int32_t f0;");
    has(out, "sc_str f1;");
    free(out);

    CHECK_EQ_STR(cty_name(w, f.point), "sc_U1tU5craftT5Point");
    out = render(w);
    has(out, "struct sc_U1tU5craftT5Point {");
    has(out, "int32_t x;");
    has(out, "int32_t y;");
    has(out, "};");
    free(out);

    /* Keyword field names are escaped (Q70). */
    pd = tyfix_decl(&f, "Kw", ADF_STRUCT);
    tyfix_field(&f, pd, "int", f.prim[P_I32]);
    tyfix_field(&f, pd, "count", f.prim[P_I32]);
    pt = tyfix_adt(&f, pd, NULL, 0);
    out = render(w);
    free(out);
    n = cty_name(w, pt);
    CHECK_EQ_STR(n, "sc_U1tU5craftT2Kw");
    out = render(w);
    has(out, "int32_t sc_Xint;");
    has(out, "int32_t count;");
    free(out);

    tyfix_free(&f);
    arena_free(a);
}

static void test_ctype_agg(void) {
    Arena *a = arena_new();
    TyFix f;
    Cw *w;
    LayoutModel lm;
    TargetCfg tc;
    TyFixDecl *held_d, *s_d, *u_d, *pe_d, *node_d;
    TyFixVariant *v;
    const Type *held_ty, *s_ty, *u_ty, *pe_ty, *node_ty;
    const char *n;
    char *out;

    tcfg_host(&tc);
    layout_model_from(&tc, &lm);
    tyfix_new(&f);
    w = cw_new(a, NULL, "t.craft", false);
    ctype_bind(w, f.tc, "t.craft");
    cw_set_model(w, &lm);

    /* Q205: Held fields have no storage; layout checks agree. */
    held_d = tyfix_decl(&f, "Held", ADF_STRUCT | ADF_HELD);
    held_ty = tyfix_adt(&f, held_d, NULL, 0);
    s_d = tyfix_decl(&f, "S", ADF_STRUCT);
    tyfix_field(&f, s_d, "h", held_ty);
    tyfix_field(&f, s_d, "x", f.prim[P_I32]);
    s_ty = tyfix_adt(&f, s_d, NULL, 0);
    n = cty_name(w, s_ty);
    out = render(w);
    has(out, "struct sc_U1tU5craftT1S {");
    has(out, "int32_t x;");
    CHECK(strstr(out, " h;") == NULL);
    free(out);
    {
        const LayoutChk *chks;
        size_t cnt = 0, i;
        int found = 0;

        chks = cw_checks(w, &cnt);
        for (i = 0; i < cnt; i++)
            if (chks[i].kind == LC_SIZE && strstr(chks[i].c_expr, n) && chks[i].expect == 4)
                found = 1;
        CHECK(found);
    }

    /* pragma(packed)/pragma(align(N)) come from LayoutTypeOps.pragmas. */
    u_d = tyfix_decl(&f, "Packed", ADF_STRUCT);
    u_d->pragmas = LP_PACKED | LP_ALIGN;
    u_d->align = 8;
    tyfix_field(&f, u_d, "a", f.prim[P_U8]);
    tyfix_field(&f, u_d, "b", f.prim[P_I32]);
    u_ty = tyfix_adt(&f, u_d, NULL, 0);
    n = cty_name(w, u_ty);
    out = render(w);
    has(out, "__attribute__((packed, aligned(8)))");
    free(out);

    /* Q200: plain enum with underlying T is typedef T' E. */
    {
        TyFixDecl *e_d = tyfix_decl(&f, "Mode", ADF_ENUM);
        const Type *e_ty;

        tyfix_variant(&f, e_d, "Idle");
        tyfix_variant(&f, e_d, "Run");
        tyfix_underlying(e_d, f.prim[P_U8]);
        e_ty = tyfix_adt(&f, e_d, NULL, 0);
        n = cty_name(w, e_ty);
        out = render(w);
        has(out, "typedef uint8_t sc_U1tU5craftT4Mode;");
        free(out);
    }

    /* payload enum with underlying tag type */
    pe_d = tyfix_decl(&f, "Shape", ADF_ENUM);
    v = tyfix_variant(&f, pe_d, "Dot");
    (void)v;
    v = tyfix_variant(&f, pe_d, "Circle");
    tyfix_variant_field(&f, v, f.prim[P_I32]);
    tyfix_underlying(pe_d, f.prim[P_U16]);
    pe_ty = tyfix_adt(&f, pe_d, NULL, 0);
    n = cty_name(w, pe_ty);
    out = render(w);
    has(out, "struct sc_U1tU5craftT5Shape {");
    has(out, "uint16_t tag;");
    has(out, "union {");
    has(out, "} payload;");
    has(out, "int32_t Circle;");
    has(out, "};");
    free(out);

    /* pointer recursion: forward tag then definition, no cycle error */
    node_d = tyfix_decl(&f, "Node", ADF_STRUCT);
    node_ty = tyfix_adt(&f, node_d, NULL, 0);
    node_d->nfields = 1;
    node_d->field_names[0] = intern(f.names, "next", 4);
    node_d->fields[0] = ty_ptr(f.tc, node_ty);
    n = cty_name(w, node_ty);
    out = render(w);
    has(out, "typedef struct sc_U1tU5craftT4Node sc_U1tU5craftT4Node;");
    has(out, "sc_U1tU5craftT4Node *next;");
    CHECK(strstr(out, "recursive aggregate") == NULL);
    free(out);

    tyfix_free(&f);
    arena_free(a);
}

int main(void) {
    test_mono();
    test_ctype_basics();
    test_ctype_agg();
    TEST_MAIN_END()
}
