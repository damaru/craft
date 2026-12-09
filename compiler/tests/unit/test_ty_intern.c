#include "harness.h"
#include "arena.h"
#include "intern.h"
#include "sema/tyintern.h"
#include "sema/types.h"

#include <stdint.h>

/* tyintern.h is internal, but map_count on ti->types is the only way to see
   that random constructor calls share nodes; there is no public tyctx_free. */

typedef struct Ctx {
    Arena *a;
    Interner *names;
    TyCtx *tc;
} Ctx;

static Ctx ctx_new(void) {
    Ctx c;

    c.a = arena_new();
    c.names = intern_new();
    c.tc = tyctx_new(c.a, c.names);
    return c;
}

static void ctx_free(Ctx *c) {
    tyintern_free(tyctx_intern(c->tc));
    intern_free(c->names);
    arena_free(c->a);
}

static void test_pointer_equality(void) {
    Ctx c = ctx_new();
    TyCtx *tc = c.tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const Type *ptr, *ptr2, *ptr3;
    const Type *ref_a, *ref_a2, *ref_b, *ref_e, *ref_null;
    const Region *a = region_named(tc, intern(c.names, "a", 1), 0);
    const Region *b = region_named(tc, intern(c.names, "b", 1), 0);
    const Region *e = region_elided(tc);
    const Type *t1 = ty_ptr(tc, i32);
    const Type *t2 = ty_ptr(tc, i32);
    const Type *arr1, *arr2;
    const ConstTerm *len4 = cterm_val(tc, 4);
    const Type *leaf[2];
    const Type *tuple1, *tuple2;
    const Type *fn1, *fn2;
    const Type *v1, *v2;

    CHECK(ty_prim(tc, P_I32) == i32);
    CHECK(ty_prim(tc, P_U8) == u8);
    CHECK(i32 != u8);
    CHECK(ty_err(tc) == ty_err(tc));

    ptr = ty_ptr(tc, i32);
    ptr2 = ty_ptr(tc, i32);
    ptr3 = ty_ptr(tc, u8);
    CHECK(ptr == ptr2);
    CHECK(ty_ptr(tc, t1) == ty_ptr(tc, ptr));
    CHECK(ptr != ptr3);
    CHECK(ty_const(tc, i32) == ty_const(tc, i32));
    CHECK(ty_own(tc, i32) == ty_own(tc, i32));
    CHECK(ty_gc(tc, i32) == ty_gc(tc, i32));
    CHECK(ty_const(tc, i32) != ty_own(tc, i32));
    CHECK(t1 == t2);

    ref_a = ty_ref(tc, a, i32);
    ref_a2 = ty_ref(tc, a, i32);
    ref_b = ty_ref(tc, b, i32);
    ref_e = ty_ref(tc, e, i32);
    ref_null = ty_ref(tc, NULL, i32);
    CHECK(ref_a == ref_a2);
    CHECK(ref_a != ref_b);
    CHECK(ref_a != ref_e);
    CHECK(ref_e == ref_null);
    CHECK(ty_mut(tc, a, i32) == ty_mut(tc, a, i32));
    CHECK(ty_mut(tc, a, i32) != ref_a);
    CHECK(ty_slice(tc, a, i32, false) == ty_slice(tc, a, i32, false));
    CHECK(ty_slice(tc, a, i32, false) != ty_slice(tc, a, i32, true));
    CHECK(ty_str(tc, a) == ty_str(tc, a));
    CHECK(ty_str(tc, a) != ty_str(tc, e));

    CHECK(region_named(tc, intern(c.names, "a", 1), 0) == a);
    CHECK(region_named(tc, intern(c.names, "a", 1), 1) != a);
    CHECK(region_named(tc, intern(c.names, "b", 1), 0) == b);
    CHECK(region_static(tc) == region_static(tc));
    CHECK(region_elided(tc) == e);

    CHECK(cterm_val(tc, 4) == len4);
    CHECK(cterm_val(tc, 5) != len4);
    CHECK(cterm_param(tc, &c, 0) == cterm_param(tc, &c, 0));
    CHECK(cterm_param(tc, &c, 0) != cterm_param(tc, &c, 1));
    CHECK(cterm_neutral(tc, 0x1234) == cterm_neutral(tc, 0x1234));
    CHECK(cterm_neutral(tc, 0x1234) != cterm_neutral(tc, 0x1235));

    arr1 = ty_array(tc, i32, len4);
    arr2 = ty_array(tc, i32, cterm_val(tc, 4));
    CHECK(arr1 == arr2);
    CHECK(arr1 != ty_array(tc, i32, cterm_val(tc, 5)));
    CHECK(arr1 != ty_array(tc, u8, len4));
    CHECK(ty_vec(tc, i32, len4) == ty_vec(tc, i32, len4));
    CHECK(ty_mask(tc, len4) == ty_mask(tc, len4));

    leaf[0] = i32;
    leaf[1] = u8;
    tuple1 = ty_tuple(tc, leaf, 2);
    tuple2 = ty_tuple(tc, leaf, 2);
    CHECK(tuple1 == tuple2);
    leaf[0] = u8;
    leaf[1] = i32;
    CHECK(ty_tuple(tc, leaf, 2) != tuple1);

    leaf[0] = i32;
    fn1 = ty_fn(tc, leaf, 1, u8, 0);
    fn2 = ty_fn(tc, leaf, 1, u8, 0);
    CHECK(fn1 == fn2);
    CHECK(ty_fn(tc, leaf, 1, u8, FN_VARIADIC) != fn1);
    CHECK(ty_fn(tc, leaf, 1, i32, 0) != fn1);

    v1 = ty_var(tc, VK_GENERAL, (Pos){ 0 }, false);
    v2 = ty_var(tc, VK_GENERAL, (Pos){ 0 }, false);
    CHECK(v1 != v2);
    CHECK(v1 != ty_var(tc, VK_INT, (Pos){ 0 }, false));

    ctx_free(&c);
}

static uint32_t rnd(uint64_t *s) {
    *s = *s * 6364136223846793005ull + 1442695040888963407ull;
    return (uint32_t)(*s >> 32);
}

enum { RK_PTR, RK_CONST, RK_OWN, RK_GC, RK_REF, RK_MUT, RK_SLICE,
       RK_ARRAY, RK_TUPLE, RK_FN, RK_ADT1, RK_ADT0, RK_COUNT };

typedef struct Spec { uint32_t k, a, b, c, d; } Spec;

static const Type *make(TyCtx *tc, const Type *const *leaf, uint32_t nleaf,
                        const Region *const *reg, uint32_t nreg,
                        const ConstTerm *const *ct, uint32_t nct,
                        const void *const *decls, const Spec *s) {
    const Type *args[1];
    const Region *rgs[1];
    const ConstTerm *cargs[1];

    args[0] = leaf[s->a % nleaf];
    rgs[0] = reg[s->b % nreg];
    cargs[0] = ct[s->c % nct];
    switch (s->k) {
    case RK_PTR:   return ty_ptr(tc, leaf[s->a % nleaf]);
    case RK_CONST: return ty_const(tc, leaf[s->a % nleaf]);
    case RK_OWN:   return ty_own(tc, leaf[s->a % nleaf]);
    case RK_GC:    return ty_gc(tc, leaf[s->a % nleaf]);
    case RK_REF:   return ty_ref(tc, rgs[0], leaf[s->a % nleaf]);
    case RK_MUT:   return ty_mut(tc, rgs[0], leaf[s->a % nleaf]);
    case RK_SLICE: return ty_slice(tc, rgs[0], leaf[s->a % nleaf], (s->c & 1) != 0);
    case RK_ARRAY: return ty_array(tc, leaf[s->a % nleaf], ct[s->b % nct]);
    case RK_TUPLE: {
        const Type *two[2] = { leaf[s->a % nleaf], leaf[s->b % nleaf] };
        return ty_tuple(tc, two, 2);
    }
    case RK_FN:    return ty_fn(tc, args, 1, leaf[s->b % nleaf],
                                (s->c & 1) ? FN_VARIADIC : 0);
    case RK_ADT1:  return ty_adt(tc, decls[s->d % 2], args, 1, rgs, 1, cargs, 1);
    case RK_ADT0:  return ty_adt(tc, decls[s->d % 2], NULL, 0, rgs, 1, cargs, 1);
    default:       return ty_err(tc);
    }
}

static void test_random_dedup(void) {
    Ctx c = ctx_new();
    TyCtx *tc = c.tc;
    const Type *leaf[12];
    const Region *reg[8];
    const ConstTerm *ct[8];
    const void *decls[2] = { &leaf[0], &leaf[1] };
    const Type *seen[10000];
    uint32_t nseen = 0;
    uint64_t seed = 0x5afec0de12345678ull;

    leaf[0] = ty_prim(tc, P_I8);
    leaf[1] = ty_prim(tc, P_I16);
    leaf[2] = ty_prim(tc, P_I32);
    leaf[3] = ty_prim(tc, P_I64);
    leaf[4] = ty_prim(tc, P_U8);
    leaf[5] = ty_prim(tc, P_U16);
    leaf[6] = ty_prim(tc, P_BOOL);
    leaf[7] = ty_prim(tc, P_VOID);
    leaf[8] = ty_prim(tc, P_F32);
    leaf[9] = ty_err(tc);
    leaf[10] = ty_str(tc, region_elided(tc));
    leaf[11] = ty_str(tc, region_static(tc));
    CHECK_EQ_INT(map_count(tyctx_intern(tc)->types), 12);

    reg[0] = region_elided(tc);
    reg[1] = region_static(tc);
    for (uint32_t i = 2; i < 8; i++) {
        char nm[2] = { (char)('a' + i), 0 };
        reg[i] = region_named(tc, intern(c.names, nm, 1), i);
    }
    for (uint32_t i = 0; i < 6; i++)
        ct[i] = cterm_val(tc, i);
    ct[6] = cterm_param(tc, &c, 0);
    ct[7] = cterm_neutral(tc, 0xabcdef);

    for (uint32_t i = 0; i < 10000; i++) {
        Spec s;
        const Type *x, *y;
        uint32_t j;

        s.k = rnd(&seed) % RK_COUNT;
        s.a = rnd(&seed);
        s.b = rnd(&seed);
        s.c = rnd(&seed);
        s.d = rnd(&seed);
        x = make(tc, leaf, 12, reg, 8, ct, 8, decls, &s);
        y = make(tc, leaf, 12, reg, 8, ct, 8, decls, &s);
        CHECK(x == y);
        for (uint32_t ci = 0; ci < 2; ci++) {
            const Type *cur = ci ? x->shape : x;

            for (j = 0; j < nseen; j++)
                if (seen[j] == cur)
                    break;
            if (j == nseen) {
                CHECK(nseen < 10000);
                seen[nseen++] = cur;
            }
        }
    }

    /* Every constructed node is one of a bounded family: ptr/const/own/gc
       (4*12), ref/mut/slice (3*12*8), array (12*8), tuple (12*12),
       fn (12*12*2), adt1 (12*8*8*2), adt0 (8*8*2). */
    CHECK(nseen <= 4096);
    CHECK_EQ_INT(map_count(tyctx_intern(tc)->types), 12 + nseen);
    ctx_free(&c);
}

static void test_shape(void) {
    Ctx c = ctx_new();
    TyCtx *tc = c.tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const Region *a = region_named(tc, intern(c.names, "a", 1), 0);
    const Region *b = region_named(tc, intern(c.names, "b", 1), 0);
    const Region *e = region_elided(tc);
    const Type *ref_a = ty_ref(tc, a, i32);
    const Type *ref_b = ty_ref(tc, b, i32);
    const Type *ref_e = ty_ref(tc, e, i32);
    const Type *mut_a = ty_mut(tc, a, i32);
    const Type *mut_e = ty_mut(tc, e, i32);
    const Type *slice_a = ty_slice(tc, a, i32, false);
    const Type *slice_e = ty_slice(tc, e, i32, false);
    const Type *str_a = ty_str(tc, a);
    const Type *str_e = ty_str(tc, e);
    const Type *arr_a, *arr_e;
    const ConstTerm *n4 = cterm_val(tc, 4);
    const Type *pair_a, *pair_e, *pair_ab;
    const Type *fn_a, *fn_e;
    const Type *adt_a, *adt_e, *adt_ab, *adt_ee;
    const Type *arg_a[1], *arg_e[1];
    const Region *rg_a[1], *rg_e[1], *rg_ab[2], *rg_ee[2];
    const void *decl = &i32;

    CHECK_EQ_INT(i32->kind, TY_PRIM);
    CHECK(i32->shape == i32);
    CHECK(!(i32->flags & TF_HAS_REGION));
    CHECK(ref_e->shape == ref_e);
    CHECK(mut_e->shape == mut_e);
    CHECK(slice_e->shape == slice_e);
    CHECK(str_e->shape == str_e);
    CHECK(!(ref_e->flags & TF_HAS_REGION));

    CHECK(ref_a->flags & TF_HAS_REGION);
    CHECK(ref_a->shape != ref_a);
    CHECK(ref_a->shape == ref_b->shape);
    CHECK(ref_a->shape == ref_e);
    CHECK(ref_a->shape->shape == ref_a->shape);
    CHECK(ref_a->shape->rg == e);
    CHECK(!(ref_a->shape->flags & TF_HAS_REGION));
    CHECK(mut_a->shape == mut_e);
    CHECK(slice_a->shape == slice_e);
    CHECK(str_a->shape == str_e);

    arr_a = ty_array(tc, ref_a, n4);
    arr_e = ty_array(tc, ref_e, n4);
    CHECK(arr_a->shape == arr_e);
    CHECK(arr_a->shape->len == n4);

    pair_a = ty_tuple(tc, (const Type *[]){ ref_a, i32 }, 2);
    pair_e = ty_tuple(tc, (const Type *[]){ ref_e, i32 }, 2);
    pair_ab = ty_tuple(tc, (const Type *[]){ ref_a, ref_b }, 2);
    CHECK(pair_a->shape == pair_e);
    CHECK(pair_ab->shape == ty_tuple(tc, (const Type *[]){ ref_e, ref_e }, 2));
    CHECK(pair_a->shape->kids[0] == ref_e);

    fn_a = ty_fn(tc, (const Type *[]){ ref_a }, 1, u8, 0);
    fn_e = ty_fn(tc, (const Type *[]){ ref_e }, 1, u8, 0);
    CHECK(fn_a->shape == fn_e);
    CHECK(fn_a->shape->kids[0] == ref_e);

    arg_a[0] = ref_a;
    arg_e[0] = ref_e;
    rg_a[0] = a;
    rg_e[0] = e;
    rg_ab[0] = a;
    rg_ab[1] = b;
    rg_ee[0] = e;
    rg_ee[1] = e;
    adt_a = ty_adt(tc, decl, arg_a, 1, rg_a, 1, NULL, 0);
    adt_e = ty_adt(tc, decl, arg_e, 1, rg_e, 1, NULL, 0);
    adt_ab = ty_adt(tc, decl, arg_a, 1, rg_ab, 2, NULL, 0);
    adt_ee = ty_adt(tc, decl, arg_e, 1, rg_ee, 2, NULL, 0);
    CHECK(adt_a->shape == adt_e);
    CHECK(adt_a->shape->kids[0] == ref_e);
    CHECK(adt_ab->shape == adt_ee);
    CHECK(adt_ab->shape->rgs[1] == e);
    CHECK(!(adt_ab->shape->flags & TF_HAS_REGION));

    ctx_free(&c);
}

static void test_adt_args(void) {
    Ctx c = ctx_new();
    TyCtx *tc = c.tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const Region *a = region_named(tc, intern(c.names, "a", 1), 0);
    const Region *b = region_named(tc, intern(c.names, "b", 1), 0);
    const void *d1 = &i32;
    const void *d2 = &u8;
    const Type *args1[2] = { i32, u8 };
    const Type *args2[2] = { u8, i32 };
    const Region *rgs1[1] = { a };
    const Region *rgs2[1] = { b };
    const ConstTerm *cargs1[2] = { cterm_val(tc, 3), cterm_val(tc, 7) };
    const ConstTerm *cargs2[2] = { cterm_val(tc, 3), cterm_val(tc, 8) };
    const Type *t1 = ty_adt(tc, d1, args1, 2, rgs1, 1, cargs1, 2);
    const Type *t2 = ty_adt(tc, d1, args1, 2, rgs1, 1, cargs1, 2);

    CHECK(t1 == t2);
    CHECK_EQ_INT(t1->kind, TY_ADT);
    CHECK_EQ_INT(t1->n, 2);
    CHECK_EQ_INT(t1->nrg, 1);
    CHECK_EQ_INT(t1->nct, 2);
    CHECK(t1->decl == d1);
    CHECK(t1->kids[0] == i32 && t1->kids[1] == u8);
    CHECK(t1->rgs[0] == a);
    CHECK(t1->cargs[0] == cargs1[0] && t1->cargs[1] == cargs1[1]);
    CHECK(ty_adt(tc, d1, args1, 2, rgs1, 1, cargs1, 2) == t1);

    CHECK(ty_adt(tc, d2, args1, 2, rgs1, 1, cargs1, 2) != t1);
    CHECK(ty_adt(tc, d1, args2, 2, rgs1, 1, cargs1, 2) != t1);
    CHECK(ty_adt(tc, d1, args1, 1, rgs1, 1, cargs1, 2) != t1);
    CHECK(ty_adt(tc, d1, args1, 2, rgs2, 1, cargs1, 2) != t1);
    CHECK(ty_adt(tc, d1, args1, 2, rgs1, 0, cargs1, 2) != t1);
    CHECK(ty_adt(tc, d1, args1, 2, rgs1, 1, cargs2, 2) != t1);
    CHECK(ty_adt(tc, NULL, NULL, 0, NULL, 0, NULL, 0)
          == ty_adt(tc, NULL, NULL, 0, NULL, 0, NULL, 0));

    {
        const ConstTerm *cp = cterm_param(tc, d1, 0);
        const ConstTerm *cn = cterm_neutral(tc, 0x99);
        const ConstTerm *ca[1] = { cp };
        const ConstTerm *cb[1] = { cn };
        const Type *pa = ty_adt(tc, d1, NULL, 0, NULL, 0, ca, 1);
        const Type *pb = ty_adt(tc, d1, NULL, 0, NULL, 0, cb, 1);
        const Type *pc = ty_adt(tc, d1, NULL, 0, NULL, 0, ca, 1);

        CHECK(pa == pc);
        CHECK(pa != pb);
        CHECK(pa->cargs[0] == cp);
        CHECK(pa->nct == 1 && pa->n == 0 && pa->nrg == 0);
    }

    {
        const Type *plain = ty_adt(tc, d1, args1, 2, NULL, 0, cargs1, 2);
        const Type *sh = t1->shape;
        const Region *elided[1] = { region_elided(tc) };

        CHECK(plain->shape == plain);       /* no region argument */
        CHECK(sh != t1);
        CHECK(sh == ty_adt(tc, d1, args1, 2, elided, 1, cargs1, 2));
        CHECK(sh->cargs == t1->cargs);
        CHECK_EQ_INT(sh->nct, 2);
    }

    ctx_free(&c);
}

static void test_array_lengths(void) {
    Ctx c = ctx_new();
    TyCtx *tc = c.tc;
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *u8 = ty_prim(tc, P_U8);
    const void *decl = &i32;
    const ConstTerm *v4 = cterm_val(tc, 4);
    const ConstTerm *v5 = cterm_val(tc, 5);
    const ConstTerm *cp0 = cterm_param(tc, decl, 0);
    const ConstTerm *cp1 = cterm_param(tc, decl, 1);
    const ConstTerm *n1 = cterm_neutral(tc, 0x111);
    const ConstTerm *n2 = cterm_neutral(tc, 0x222);
    const Type *a4 = ty_array(tc, i32, v4);
    const Type *b4 = ty_array(tc, i32, cterm_val(tc, 4));
    const Type *a5 = ty_array(tc, i32, v5);
    const Type *u4 = ty_array(tc, u8, v4);

    CHECK(a4 == b4);
    CHECK(a4 != a5);
    CHECK(a4 != u4);
    CHECK_EQ_INT(a4->kind, TY_ARRAY);
    CHECK(a4->elem == i32);
    CHECK(a4->len == v4);
    CHECK(a5->len == v5);
    CHECK(a4->shape == a4);

    CHECK(ty_array(tc, i32, cterm_param(tc, decl, 0)) == ty_array(tc, i32, cp0));
    CHECK(ty_array(tc, i32, cp0) != ty_array(tc, i32, cp1));
    CHECK(ty_array(tc, i32, cp0) != ty_array(tc, i32, v4));
    CHECK(ty_array(tc, i32, n1) == ty_array(tc, i32, cterm_neutral(tc, 0x111)));
    CHECK(ty_array(tc, i32, n1) != ty_array(tc, i32, n2));

    CHECK(ty_vec(tc, i32, v4) != ty_array(tc, i32, v4));
    CHECK(ty_vec(tc, i32, v4) != ty_vec(tc, i32, v5));
    CHECK(ty_mask(tc, v4) != ty_mask(tc, v5));

    ctx_free(&c);
}

int main(void) {
    test_pointer_equality();
    test_random_dedup();
    test_shape();
    test_adt_args();
    test_array_lengths();
    TEST_MAIN_END()
}
