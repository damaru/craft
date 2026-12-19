#include "harness.h"

#include <stdint.h>

#include "sema/layout_ops.h"
#include "sema/types.h"
#include "tyfix.h"

/* M3b B40: every LayoutTypeOps entry over primitives, pointers, arrays,
   tuples, structs, unions and enums with payloads, plus the declaration
   pragmas.  The fixture host answers pragmas and align directly; the ADT
   answers come through TyHost, never through HIR, so this exercises the same
   adapter path the lowerer uses. */

static void all_present(const LayoutTypeOps *ops, TyFix *f) {
    CHECK(ops != NULL);
    CHECK(ops->cx == f->tc);
    CHECK(ops->kind != NULL);
    CHECK(ops->prim != NULL);
    CHECK(ops->elem != NULL);
    CHECK(ops->array_len != NULL);
    CHECK(ops->nfields != NULL);
    CHECK(ops->field != NULL);
    CHECK(ops->nvariants != NULL);
    CHECK(ops->variant_payload != NULL);
    CHECK(ops->pragmas != NULL);
    CHECK(ops->align_req != NULL);
}

static void prim_and_pointer(TyFix *f, const LayoutTypeOps *ops) {
    void *cx = ops->cx;
    const Type *i32 = f->prim[P_I32];
    const Type *u8 = f->prim[P_U8];
    const Type *fn, *own_fn, *own_i32, *ref, *mut, *ref_fn, *mut_fn;
    uint64_t n = 99;
    const Type *params[1];

    CHECK_EQ_INT(ops->kind(cx, f->prim[P_VOID]), LK_VOID);
    CHECK_EQ_INT(ops->prim(cx, f->prim[P_VOID]), P_VOID);
    CHECK_EQ_INT(ops->kind(cx, i32), LK_PRIM);
    CHECK_EQ_INT(ops->prim(cx, i32), P_I32);
    CHECK_EQ_INT(ops->prim(cx, u8), P_U8);
    CHECK(ops->elem(cx, i32) == NULL);
    CHECK(!ops->array_len(cx, i32, &n));
    CHECK_EQ_U64(n, 99);
    CHECK_EQ_INT(ops->nfields(cx, i32), 0);
    CHECK(ops->field(cx, i32, 0) == NULL);
    CHECK_EQ_INT(ops->nvariants(cx, i32), 0);
    CHECK(ops->variant_payload(cx, i32, 0) == NULL);
    CHECK_EQ_INT(ops->pragmas(cx, i32), 0);
    CHECK_EQ_U64(ops->align_req(cx, i32), 0);

    CHECK_EQ_INT(ops->kind(cx, f->str), LK_STR);

    CHECK_EQ_INT(ops->kind(cx, f->ptr_i32), LK_PTR);
    CHECK(ops->elem(cx, f->ptr_i32) == i32);
    CHECK_EQ_INT(ops->kind(cx, f->ptr_const_i32), LK_PTR);
    CHECK(ops->kind(cx, ops->elem(cx, f->ptr_const_i32)) == LK_PTR);

    ref = ty_ref(f->tc, region_elided(f->tc), i32);
    mut = ty_mut(f->tc, region_elided(f->tc), i32);
    CHECK_EQ_INT(ops->kind(cx, ref), LK_PTR);
    CHECK_EQ_INT(ops->kind(cx, mut), LK_PTR);
    CHECK(ops->elem(cx, ref) == i32);
    CHECK(ops->elem(cx, mut) == i32);

    own_i32 = ty_own(f->tc, i32);
    CHECK_EQ_INT(ops->kind(cx, own_i32), LK_PTR);
    CHECK(ops->elem(cx, own_i32) == i32);

    params[0] = i32;
    fn = ty_fn(f->tc, params, 1, i32, 0);
    own_fn = ty_own(f->tc, fn);
    CHECK_EQ_INT(ops->kind(cx, fn), LK_FNPTR);
    CHECK_EQ_INT(ops->kind(cx, own_fn), LK_CLOSURE);
    CHECK(ops->closure_owned != NULL && ops->closure_owned(cx, own_fn));
    /* A non-escaping closure is the two-pointer struct of language.md §9.5. */
    ref_fn = ty_ref(f->tc, region_elided(f->tc), fn);
    mut_fn = ty_mut(f->tc, region_elided(f->tc), fn);
    CHECK_EQ_INT(ops->kind(cx, ref_fn), LK_CLOSURE);
    CHECK_EQ_INT(ops->kind(cx, mut_fn), LK_CLOSURE);
    CHECK(ops->closure_owned != NULL && !ops->closure_owned(cx, ref_fn));
    CHECK(ops->closure_owned != NULL && !ops->closure_owned(cx, mut_fn));
    CHECK(ops->elem(cx, ref_fn) == fn);
}

static void arrays_and_slices(TyFix *f, const LayoutTypeOps *ops) {
    void *cx = ops->cx;
    const Type *i32 = f->prim[P_I32];
    const Type *arr;
    uint64_t n = 0;

    CHECK_EQ_INT(ops->kind(cx, f->array_i32_4), LK_ARRAY);
    CHECK(ops->elem(cx, f->array_i32_4) == i32);
    CHECK(ops->array_len(cx, f->array_i32_4, &n));
    CHECK_EQ_U64(n, 4);

    arr = ty_array(f->tc, i32, cterm_param(f->tc, f->point_decl, 0));
    CHECK_EQ_INT(ops->kind(cx, arr), LK_ARRAY);
    CHECK(!ops->array_len(cx, arr, &n));
    CHECK_EQ_U64(n, 4);

    CHECK_EQ_INT(ops->kind(cx, f->slice_i32), LK_SLICE);
    CHECK_EQ_INT(ops->kind(cx, f->slice_mut_i32), LK_SLICE);
    CHECK(ops->elem(cx, f->slice_i32) == i32);
    CHECK(ops->elem(cx, f->slice_mut_i32) == i32);
    CHECK(!ops->array_len(cx, f->slice_i32, &n));
}

static void tuples(TyFix *f, const LayoutTypeOps *ops) {
    void *cx = ops->cx;

    CHECK_EQ_INT(ops->kind(cx, f->tuple_i32_str), LK_TUPLE);
    CHECK_EQ_INT(ops->nfields(cx, f->tuple_i32_str), 2);
    CHECK(ops->field(cx, f->tuple_i32_str, 0) == f->prim[P_I32]);
    CHECK(ops->field(cx, f->tuple_i32_str, 1) == f->str);
    CHECK(ops->field(cx, f->tuple_i32_str, 2) == NULL);
    CHECK(ops->elem(cx, f->tuple_i32_str) == NULL);
    CHECK_EQ_INT(ops->nvariants(cx, f->tuple_i32_str), 0);
    CHECK_EQ_INT(ops->pragmas(cx, f->tuple_i32_str), 0);
}

static void aggregates(TyFix *f, const LayoutTypeOps *ops) {
    void *cx = ops->cx;
    TyFixDecl *u = tyfix_decl(f, "U", ADF_UNION);
    TyFixDecl *p = tyfix_decl(f, "Packed", ADF_STRUCT);
    TyFixDecl *al = tyfix_decl(f, "Aligned", ADF_STRUCT);
    TyFixDecl *both = tyfix_decl(f, "PackedAligned", ADF_STRUCT);
    TyFixDecl *op = tyfix_decl(f, "Opaque", ADF_OPAQUE);
    const Type *ut, *pt, *alt, *botht, *opt;

    CHECK_EQ_INT(ops->kind(cx, f->point), LK_STRUCT);
    CHECK_EQ_INT(ops->nfields(cx, f->point), 2);
    CHECK(ops->field(cx, f->point, 0) == f->prim[P_I32]);
    CHECK(ops->field(cx, f->point, 1) == f->prim[P_I32]);
    CHECK(ops->field(cx, f->point, 2) == NULL);
    CHECK_EQ_INT(ops->nvariants(cx, f->point), 0);
    CHECK(ops->variant_payload(cx, f->point, 0) == NULL);
    CHECK_EQ_INT(ops->pragmas(cx, f->point), 0);
    CHECK_EQ_U64(ops->align_req(cx, f->point), 0);

    tyfix_field(f, u, "a", f->prim[P_U8]);
    tyfix_field(f, u, "b", f->prim[P_I64]);
    ut = tyfix_adt(f, u, NULL, 0);
    CHECK_EQ_INT(ops->kind(cx, ut), LK_UNION);
    CHECK_EQ_INT(ops->nfields(cx, ut), 2);
    CHECK(ops->field(cx, ut, 0) == f->prim[P_U8]);
    CHECK(ops->field(cx, ut, 1) == f->prim[P_I64]);

    tyfix_field(f, p, "a", f->prim[P_U8]);
    tyfix_field(f, p, "b", f->prim[P_I32]);
    p->pragmas = LP_PACKED;
    pt = tyfix_adt(f, p, NULL, 0);
    CHECK_EQ_INT(ops->kind(cx, pt), LK_STRUCT);
    CHECK_EQ_INT(ops->pragmas(cx, pt), LP_PACKED);
    CHECK_EQ_U64(ops->align_req(cx, pt), 0);

    tyfix_field(f, al, "x", f->prim[P_I32]);
    al->pragmas = LP_ALIGN;
    al->align = 32;
    alt = tyfix_adt(f, al, NULL, 0);
    CHECK_EQ_INT(ops->pragmas(cx, alt), LP_ALIGN);
    CHECK_EQ_U64(ops->align_req(cx, alt), 32);

    tyfix_field(f, both, "a", f->prim[P_U8]);
    tyfix_field(f, both, "b", f->prim[P_U64]);
    both->pragmas = LP_PACKED | LP_ALIGN;
    both->align = 16;
    botht = tyfix_adt(f, both, NULL, 0);
    CHECK_EQ_INT(ops->pragmas(cx, botht), LP_PACKED | LP_ALIGN);
    CHECK_EQ_U64(ops->align_req(cx, botht), 16);

    opt = tyfix_adt(f, op, NULL, 0);
    CHECK_EQ_INT(ops->kind(cx, opt), LK_OPAQUE);
    CHECK_EQ_INT(ops->nfields(cx, opt), 0);
    CHECK_EQ_INT(ops->nvariants(cx, opt), 0);
    CHECK_EQ_INT(ops->pragmas(cx, opt), 0);
}

static void enums(TyFix *f, const LayoutTypeOps *ops) {
    void *cx = ops->cx;
    TyFixDecl *e = tyfix_decl(f, "Payload", ADF_ENUM);
    TyFixVariant *v;
    const Type *et, *p;

    CHECK_EQ_INT(ops->kind(cx, f->color), LK_ENUM);
    CHECK_EQ_INT(ops->nvariants(cx, f->color), 3);
    CHECK(ops->variant_payload(cx, f->color, 0) == NULL);
    CHECK(ops->variant_payload(cx, f->color, 2) == NULL);
    CHECK_EQ_INT(ops->nfields(cx, f->color), 0);
    CHECK(ops->field(cx, f->color, 0) == NULL);

    CHECK_EQ_INT(ops->kind(cx, f->opt_i32), LK_ENUM);
    CHECK_EQ_INT(ops->nvariants(cx, f->opt_i32), 2);
    CHECK(ops->variant_payload(cx, f->opt_i32, 0) == f->prim[P_I32]);
    CHECK(ops->variant_payload(cx, f->opt_i32, 1) == NULL);

    v = tyfix_variant(f, e, "One");
    tyfix_variant_field(f, v, f->prim[P_I32]);
    v = tyfix_variant(f, e, "None");
    v = tyfix_variant(f, e, "Two");
    tyfix_variant_field(f, v, f->prim[P_U8]);
    tyfix_variant_field(f, v, f->str);
    et = tyfix_adt(f, e, NULL, 0);

    CHECK_EQ_INT(ops->kind(cx, et), LK_ENUM);
    CHECK_EQ_INT(ops->nvariants(cx, et), 3);
    CHECK(ops->variant_payload(cx, et, 0) == f->prim[P_I32]);
    CHECK(ops->variant_payload(cx, et, 1) == NULL);
    p = ops->variant_payload(cx, et, 2);
    CHECK(p != NULL);
    CHECK_EQ_INT(ops->kind(cx, p), LK_TUPLE);
    CHECK_EQ_INT(ops->nfields(cx, p), 2);
    CHECK(ops->field(cx, p, 0) == f->prim[P_U8]);
    CHECK(ops->field(cx, p, 1) == f->str);
}

int main(void) {
    TyFix f;
    const LayoutTypeOps *ops;

    tyfix_new(&f);
    ops = tc_layout_ops(f.tc);
    all_present(ops, &f);
    prim_and_pointer(&f, ops);
    arrays_and_slices(&f, ops);
    tuples(&f, ops);
    aggregates(&f, ops);
    enums(&f, ops);
    tyfix_free(&f);
    TEST_MAIN_END();
}
