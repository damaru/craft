#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "sema/types.h"
#include "sema/tyintern.h"

/* M3a A16: one golden canonical string per TyKind, plus the spellings the
   surface sugar prints as ([]T, ^[]T, [N]T, `T or E` -> Result(T, E),
   vec(T, N), mask(N)). */

typedef struct Tcx { TyCtx *tc; Interner *in; } Tcx;

typedef struct Host {
    Interner *in;
    const void *decl[8];
    const char *name[8];
    uint32_t n;
} Host;

static int d_result, d_err, d_foo, d_buf, d_req;

static Sym sym(Tcx *x, const char *s) { return intern(x->in, s, strlen(s)); }

static Sym host_name(void *self, const void *decl) {
    Host *h = self;

    for (uint32_t i = 0; i < h->n; i++)
        if (h->decl[i] == decl)
            return intern(h->in, h->name[i], strlen(h->name[i]));
    return 0;
}

static Sym host_param_name(void *self, const void *decl, uint32_t idx) {
    static const char *const names[] = { "T", "N", "E" };
    Host *h = self;

    (void)decl;
    if (idx < sizeof names / sizeof names[0])
        return intern(h->in, names[idx], strlen(names[idx]));
    return 0;
}

static void host_bind(Host *h, const void *decl, const char *name) {
    h->decl[h->n] = decl;
    h->name[h->n] = name;
    h->n++;
}

static char g_out[512];

static const char *spell(TyCtx *tc, const Type *t) {
    ty_str_buf(tc, t, g_out, sizeof g_out);
    return g_out;
}

static void test_prims(Tcx *x) {
    TyCtx *tc = x->tc;

    CHECK_EQ_STR(spell(tc, ty_prim(tc, P_I32)), "i32");
    CHECK_EQ_STR(spell(tc, ty_prim(tc, P_U8)), "u8");
    CHECK_EQ_STR(spell(tc, ty_prim(tc, P_F64)), "f64");
    CHECK_EQ_STR(spell(tc, ty_prim(tc, P_BOOL)), "bool");
    CHECK_EQ_STR(spell(tc, ty_prim(tc, P_VOID)), "void");
    CHECK_EQ_STR(spell(tc, ty_err(tc)), "<error>");
}

static void test_str(Tcx *x) {
    TyCtx *tc = x->tc;

    CHECK_EQ_STR(spell(tc, ty_str(tc, NULL)), "str(_)");
    CHECK_EQ_STR(spell(tc, ty_str(tc, region_static(tc))), "str(static)");
    CHECK_EQ_STR(spell(tc, ty_str(tc, region_named(tc, sym(x, "a"), 0))), "str(a)");
}

static void test_wrappers(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);

    CHECK_EQ_STR(spell(tc, ty_ptr(tc, i32)), "ptr(i32)");
    CHECK_EQ_STR(spell(tc, ty_ptr(tc, ty_const(tc, i32))), "ptr(const(i32))");
    CHECK_EQ_STR(spell(tc, ty_const(tc, i32)), "const(i32)");
    CHECK_EQ_STR(spell(tc, ty_own(tc, i32)), "own(i32)");
    CHECK_EQ_STR(spell(tc, ty_gc(tc, u8)), "gc(u8)");
}

static void test_regions(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);

    CHECK_EQ_STR(spell(tc, ty_ref(tc, NULL, i32)), "ref(_, i32)");
    CHECK_EQ_STR(spell(tc, ty_ref(tc, region_static(tc), i32)), "ref(static, i32)");
    CHECK_EQ_STR(spell(tc, ty_ref(tc, region_named(tc, sym(x, "a"), 0), i32)), "ref(a, i32)");
    CHECK_EQ_STR(spell(tc, ty_mut(tc, region_named(tc, sym(x, "b"), 0), i32)), "mut(b, i32)");
}

static void test_slices(Tcx *x) {
    TyCtx *tc = x->tc;

    CHECK_EQ_STR(spell(tc, ty_slice(tc, NULL, ty_prim(tc, P_I32), false)), "[]i32");
    CHECK_EQ_STR(spell(tc, ty_slice(tc, NULL, ty_prim(tc, P_U8), true)), "^[]u8");
}

static void test_arrays(Tcx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &d_foo, 1);
    const ConstTerm *plus1, *half;
    unsigned err;

    plus1 = cterm_arith(tc, CTO_ADD, n, cterm_val(tc, 1), &err);
    CHECK_EQ_INT(err, 0);
    half = cterm_arith(tc, CTO_DIV, n, cterm_val(tc, 2), &err);
    CHECK_EQ_INT(err, 0);

    CHECK_EQ_STR(spell(tc, ty_array(tc, ty_prim(tc, P_F32), cterm_val(tc, 8))), "[8]f32");
    CHECK_EQ_STR(spell(tc, ty_array(tc, ty_prim(tc, P_I32), n)), "[N]i32");
    CHECK_EQ_STR(spell(tc, ty_array(tc, ty_prim(tc, P_I32), plus1)), "[N+1]i32");
    CHECK_EQ_STR(spell(tc, ty_array(tc, ty_prim(tc, P_U8), half)), "[N/2]u8");
}

static void test_tuple_fn(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *f64 = ty_prim(tc, P_F64);
    const Type *b = ty_prim(tc, P_BOOL);
    const Type *v = ty_prim(tc, P_VOID);
    const Type *tuple[2] = { i32, f64 };
    const Type *params[2] = { i32, b };
    const Type *one[1] = { i32 };

    CHECK_EQ_STR(spell(tc, ty_tuple(tc, tuple, 2)), "(i32, f64)");
    CHECK_EQ_STR(spell(tc, ty_fn(tc, params, 2, i32, 0)), "(i32, bool) -> i32");
    CHECK_EQ_STR(spell(tc, ty_fn(tc, NULL, 0, v, 0)), "() -> void");
    CHECK_EQ_STR(spell(tc, ty_fn(tc, one, 1, v, FN_VARIADIC)), "(i32, ...) -> void");
    CHECK_EQ_STR(spell(tc, ty_fn(tc, NULL, 0, v, FN_VARIADIC)), "(...) -> void");
}

static void test_adt(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *err = ty_adt(tc, &d_err, NULL, 0, NULL, 0, NULL, 0);
    const Type *res_args[2] = { i32, err };
    const Type *buf_args[1] = { ty_param(tc, &d_foo, 0) };
    const Region *rgs[1] = { region_named(tc, sym(x, "a"), 0) };
    const ConstTerm *n = cterm_param(tc, &d_foo, 1);
    const ConstTerm *plus1 = cterm_arith(tc, CTO_ADD, n, cterm_val(tc, 1), NULL);
    const ConstTerm *cargs[1] = { plus1 };
    const Type *foo_args[1] = { i32 };

    CHECK_EQ_STR(spell(tc, ty_adt(tc, &d_result, NULL, 0, NULL, 0, NULL, 0)), "Result");
    CHECK_EQ_STR(spell(tc, ty_adt(tc, &d_result, res_args, 2, NULL, 0, NULL, 0)),
                 "Result(i32, Err)");
    CHECK_EQ_STR(spell(tc, ty_adt(tc, &d_buf, buf_args, 1, NULL, 0, NULL, 0)), "Buffer(T)");
    CHECK_EQ_STR(spell(tc, ty_adt(tc, &d_foo, foo_args, 1, rgs, 1, cargs, 1)),
                 "Foo(i32, a, N+1)");
}

static void test_dyn(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *args[1] = { i32 };

    CHECK_EQ_STR(spell(tc, ty_dyn(tc, DYN_REF, &d_req, NULL, 0, NULL, 0)),
                 "dyn_ref(_, Req)");
    CHECK_EQ_STR(spell(tc, ty_dyn(tc, DYN_MUT, &d_req, args, 1,
                                 region_named(tc, sym(x, "a"), 0), 0)),
                 "dyn_mut(a, Req(i32))");
    CHECK_EQ_STR(spell(tc, ty_dyn(tc, DYN_OWN, &d_req, NULL, 0,
                                 region_static(tc), DB_SEND | DB_SYNC)),
                 "dyn_own(static, Req + Send + Sync)");
}

static void test_param_vec_mask_var(Tcx *x) {
    TyCtx *tc = x->tc;
    const ConstTerm *n = cterm_param(tc, &d_foo, 1);
    const Type *var = ty_var(tc, VK_GENERAL, (Pos){ 0, 0 }, false);
    char want[32];

    CHECK_EQ_STR(spell(tc, ty_param(tc, &d_foo, 0)), "T");
    CHECK_EQ_STR(spell(tc, ty_param(tc, &d_foo, 7)), "#7");
    CHECK_EQ_STR(spell(tc, ty_vec(tc, ty_prim(tc, P_F32), cterm_val(tc, 8))), "vec(f32, 8)");
    CHECK_EQ_STR(spell(tc, ty_mask(tc, cterm_val(tc, 8))), "mask(8)");
    CHECK_EQ_STR(spell(tc, ty_mask(tc, n)), "mask(N)");

    snprintf(want, sizeof want, "?%u", var->var->id);
    CHECK_EQ_STR(spell(tc, var), want);
}

static void test_sugar(Tcx *x) {
    TyCtx *tc = x->tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *err = ty_adt(tc, &d_err, NULL, 0, NULL, 0, NULL, 0);
    const Type *res_args[2] = { i32, err };

    /* `i32 or Err` prints as its canonical constructor form. */
    CHECK_EQ_STR(spell(tc, ty_adt(tc, &d_result, res_args, 2, NULL, 0, NULL, 0)),
                 "Result(i32, Err)");
    /* `[]T` and `^[]T` are the canonical slice spellings; a const pointer is
       `ptr(const(T))`. */
    CHECK_EQ_STR(spell(tc, ty_slice(tc, region_named(tc, sym(x, "a"), 0), i32, false)), "[]i32");
    CHECK_EQ_STR(spell(tc, ty_slice(tc, region_static(tc), i32, true)), "^[]i32");
    CHECK_EQ_STR(spell(tc, ty_ptr(tc, ty_const(tc, i32))), "ptr(const(i32))");
}

static void test_fmt_file(Tcx *x) {
    const Type *t = ty_ptr(x->tc, ty_prim(x->tc, P_U8));
    char buf[64] = { 0 };
    FILE *f = tmpfile();
    size_t n;

    CHECK(f != NULL);
    if (!f)
        return;
    ty_fmt(x->tc, t, f);
    rewind(f);
    n = fread(buf, 1, sizeof buf - 1, f);
    buf[n] = '\0';
    fclose(f);
    CHECK_EQ_STR(buf, "ptr(u8)");
}

int main(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    TyCtx *tc = tyctx_new(a, in);
    Host h = { .in = in };
    TyHost host = { .self = &h, .name = host_name, .param_name = host_param_name };
    Tcx x = { .tc = tc, .in = in };

    host_bind(&h, &d_result, "Result");
    host_bind(&h, &d_err, "Err");
    host_bind(&h, &d_foo, "Foo");
    host_bind(&h, &d_buf, "Buffer");
    host_bind(&h, &d_req, "Req");
    tyctx_set_host(tc, &host);

    test_prims(&x);
    test_str(&x);
    test_wrappers(&x);
    test_regions(&x);
    test_slices(&x);
    test_arrays(&x);
    test_tuple_fn(&x);
    test_adt(&x);
    test_dyn(&x);
    test_param_vec_mask_var(&x);
    test_sugar(&x);
    test_fmt_file(&x);

    tyintern_free(tyctx_intern(tc));
    arena_free(a);
    intern_free(in);
    TEST_MAIN_END()
}
