#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <string.h>

#include "lower/emit_int.h"
#include "lower/restrict.h"
#include "sema/hir.h"
#include "tyfix.h"

static Type *mk_cell_adt(TyFix *f, Arena *a, const char *name) {
    Type *t = arena_alloc(a, sizeof *t);
    Sym sym = intern(f->names, name, strlen(name));

    memset(t, 0, sizeof *t);
    t->kind = TY_ADT;
    t->decl = (const void *)(uintptr_t)sym;
    return t;
}

static Sym stub_name(void *self, const void *decl) {
    (void)self;
    return (Sym)(uintptr_t)decl;
}

static uint32_t stub_flags(void *self, const void *decl, const void *ctx) {
    (void)self;
    (void)decl;
    (void)ctx;
    return ADF_STRUCT;
}

int main(void) {
    TyFix f;
    Arena *a;
    Cw *w;
    Emit e;
    LowerOpts o;
    HirDef fn;
    TyHost host;
    const Type *i32, *mut_i32, *ref_i32, *sl_i32, *slm_i32, *str_ty;
    const Type *cell, *ref_cell, *atomic_ty, *ref_atomic, *refcell_ty, *ref_refcell;
    const char *pro;

    tyfix_new(&f);
    memset(&host, 0, sizeof host);
    host.name = stub_name;
    host.flags = stub_flags;
    tyctx_set_host(f.tc, &host);

    a = arena_new();
    w = cw_new(a, NULL, "r.craft", false);
    ctype_bind(w, f.tc, "r.craft");
    cw_set_tyctx(w, f.tc);

    memset(&e, 0, sizeof e);
    memset(&o, 0, sizeof o);
    o.display_path = "r.craft";
    e.a = a;
    e.cw = w;
    e.o = &o;
    e.tc = f.tc;
    e.tctx = f.tc;

    memset(&fn, 0, sizeof fn);
    fn.kind = DK_FN;

    i32 = f.prim[P_I32];
    mut_i32 = ty_mut(f.tc, NULL, i32);
    ref_i32 = ty_ref(f.tc, NULL, i32);
    sl_i32 = ty_slice(f.tc, NULL, i32, false);
    slm_i32 = ty_slice(f.tc, NULL, i32, true);
    str_ty = ty_str(f.tc, NULL);

    CHECK(restrict_param(&e, &fn, mut_i32) == RSQ_RESTRICT);
    CHECK(restrict_param(&e, &fn, ref_i32) == RSQ_CONST_RESTRICT);
    CHECK(restrict_param(&e, &fn, sl_i32) == RSQ_HOIST);
    CHECK(restrict_param(&e, &fn, slm_i32) == RSQ_HOIST);
    CHECK(restrict_param(&e, &fn, str_ty) == RSQ_HOIST);

    pro = restrict_prologue_decl(&e, &fn, slm_i32, "s", 0);
    CHECK(pro != NULL && strcmp(pro, "int32_t *restrict p0 = s.ptr;") == 0);
    pro = restrict_prologue_decl(&e, &fn, sl_i32, "s", 1);
    CHECK(pro != NULL && strcmp(pro, "const int32_t *restrict p1 = s.ptr;") == 0);
    pro = restrict_prologue_decl(&e, &fn, str_ty, "s", 2);
    CHECK(pro != NULL && strcmp(pro, "const uint8_t *restrict p2 = s.ptr;") == 0);

    /* Interior-mutable types omit restrict on shared borrows. */
    cell = mk_cell_adt(&f, a, "Cell");
    ref_cell = ty_ref(f.tc, NULL, cell);
    atomic_ty = mk_cell_adt(&f, a, "Atomic");
    ref_atomic = ty_ref(f.tc, NULL, atomic_ty);
    refcell_ty = mk_cell_adt(&f, a, "RefCell");
    ref_refcell = ty_ref(f.tc, NULL, refcell_ty);
    CHECK(!ty_is_freeze(&e, cell));
    CHECK(restrict_param(&e, &fn, ref_cell) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, ref_atomic) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, ref_refcell) == RSQ_NONE);

    /* pragma(no_restrict) omits restrict on all parameters. */
    fn.attrs.flags |= PA_NO_RESTRICT;
    CHECK(restrict_param(&e, &fn, mut_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, ref_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, sl_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, str_ty) == RSQ_NONE);

    /* --restrict=off omits restrict on all parameters. */
    fn.attrs.flags = 0;
    e.restrict_off = true;
    CHECK(restrict_param(&e, &fn, mut_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, ref_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, sl_i32) == RSQ_NONE);
    CHECK(restrict_param(&e, &fn, str_ty) == RSQ_NONE);

    arena_free(a);
    tyfix_free(&f);
    TEST_MAIN_END();
}
