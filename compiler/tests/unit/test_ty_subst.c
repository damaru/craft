#include "arena.h"
#include "intern.h"
#include "sema/tyintern.h"
#include "sema/types.h"
#include "harness.h"

#include <stdint.h>

typedef struct Fix {
    Arena *a;
    Interner *names;
    TyCtx *tc;
} Fix;

static void fix_open(Fix *f) {
    f->a = arena_new();
    f->names = intern_new();
    f->tc = tyctx_new(f->a, f->names);
}

static void fix_close(Fix *f) {
    tyintern_free(tyctx_intern(f->tc));
    intern_free(f->names);
    arena_free(f->a);
}

static const Region *rg(Fix *f, const char *nm, uint32_t idx) {
    return region_named(f->tc, intern(f->names, nm, strlen(nm)), idx);
}

/* Option(T) payload instantiation: the argument slot is replaced and the
   declaration and arity survive. */
static void option_payload(void) {
    Fix f;
    TyCtx *tc;
    int opt_decl = 0;
    int other_decl = 0;
    const Type *t0, *i32, *u8, *opt_t, *got, *want;
    const Type *types[1];

    fix_open(&f);
    tc = f.tc;
    t0 = ty_param(tc, &opt_decl, 0);
    i32 = ty_prim(tc, P_I32);
    u8 = ty_prim(tc, P_U8);
    opt_t = ty_adt(tc, &opt_decl, &t0, 1, NULL, 0, NULL, 0);

    types[0] = i32;
    {
        TySubst s = { .types = types, .ntypes = 1 };
        got = ty_subst(tc, opt_t, &s);
    }
    want = ty_adt(tc, &opt_decl, &i32, 1, NULL, 0, NULL, 0);
    CHECK(got == want);
    CHECK_EQ_INT(got->kind, TY_ADT);
    CHECK(got->decl == &opt_decl);
    CHECK_EQ_INT(got->n, 1);
    CHECK(got->kids[0] == i32);

    types[0] = u8;
    CHECK(ty_subst(tc, opt_t, &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_adt(tc, &opt_decl, &u8, 1, NULL, 0, NULL, 0));

    /* A bare parameter substitutes too; a NULL slot leaves it alone. */
    CHECK(ty_subst(tc, t0, &(TySubst){ .types = types, .ntypes = 1 }) == u8);
    types[0] = NULL;
    CHECK(ty_subst(tc, t0, &(TySubst){ .types = types, .ntypes = 1 }) == t0);

    /* Declaration identity matters only structurally; another decl is another type. */
    CHECK(ty_subst(tc, opt_t, &(TySubst){ .types = types, .ntypes = 1 }) == opt_t);
    CHECK(ty_adt(tc, &other_decl, &t0, 1, NULL, 0, NULL, 0) != opt_t);

    fix_close(&f);
}

/* Two parameters select by index, not by name or position of the map. */
static void param_by_index(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const Type *p0, *p1, *i32, *u8;
    const Type *types[2];

    fix_open(&f);
    tc = f.tc;
    p0 = ty_param(tc, &d, 0);
    p1 = ty_param(tc, &d, 1);
    i32 = ty_prim(tc, P_I32);
    u8 = ty_prim(tc, P_U8);

    types[0] = i32;
    types[1] = u8;
    {
        TySubst s = { .types = types, .ntypes = 2 };
        CHECK(ty_subst(tc, p0, &s) == i32);
        CHECK(ty_subst(tc, p1, &s) == u8);
    }
    types[0] = u8;
    types[1] = i32;
    {
        TySubst s = { .types = types, .ntypes = 2 };
        CHECK(ty_subst(tc, p0, &s) == u8);
        CHECK(ty_subst(tc, p1, &s) == i32);
    }

    /* An index past ntypes is untouched regardless of what follows. */
    CHECK(ty_subst(tc, p1, &(TySubst){ .types = types, .ntypes = 1 }) == p1);

    fix_close(&f);
}

/* Nested arguments: every occurrence at every depth is rewritten. */
static void nested(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const Type *t0, *i32, *u8;
    const Type *inner, *outer, *got;
    const Type *types[1];
    const Type *pair[2];
    const ConstTerm *len;

    fix_open(&f);
    tc = f.tc;
    t0 = ty_param(tc, &d, 0);
    i32 = ty_prim(tc, P_I32);
    u8 = ty_prim(tc, P_U8);
    types[0] = i32;

    inner = ty_adt(tc, &d, &t0, 1, NULL, 0, NULL, 0);
    outer = ty_adt(tc, &d, &inner, 1, NULL, 0, NULL, 0);
    got = ty_subst(tc, outer, &(TySubst){ .types = types, .ntypes = 1 });
    CHECK(got == ty_adt(tc, &d,
                        (const Type *[]){ ty_adt(tc, &d, &i32, 1, NULL, 0, NULL, 0) },
                        1, NULL, 0, NULL, 0));

    /* Constructors with children: pointer, tuple, fn, array, vec, slice. */
    CHECK(ty_subst(tc, ty_ptr(tc, t0), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_ptr(tc, i32));
    CHECK(ty_subst(tc, ty_own(tc, t0), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_own(tc, i32));
    CHECK(ty_subst(tc, ty_const(tc, t0), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_const(tc, i32));
    CHECK(ty_subst(tc, ty_gc(tc, t0), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_gc(tc, i32));

    pair[0] = t0;
    pair[1] = u8;
    got = ty_subst(tc, ty_tuple(tc, pair, 2),
                   &(TySubst){ .types = types, .ntypes = 1 });
    {
        const Type *want[2] = { i32, u8 };
        CHECK(got == ty_tuple(tc, want, 2));
    }

    got = ty_subst(tc, ty_fn(tc, pair, 2, t0, FN_VARIADIC),
                   &(TySubst){ .types = types, .ntypes = 1 });
    {
        const Type *want[2] = { i32, u8 };
        CHECK(got == ty_fn(tc, want, 2, i32, FN_VARIADIC));
    }

    len = cterm_val(tc, 4);
    CHECK(ty_subst(tc, ty_array(tc, t0, len), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_array(tc, i32, len));
    CHECK(ty_subst(tc, ty_vec(tc, t0, len), &(TySubst){ .types = types, .ntypes = 1 }) ==
          ty_vec(tc, i32, len));

    fix_close(&f);
}

/* Substitution is simultaneous: a replacement is never walked again, so a
   chain T0 -> T1, T1 -> u8 stops at T1 when both slots are supplied. */
static void simultaneous(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const Type *t0, *t1, *u8;
    const Type *types[2];
    const Type *pair[2];

    fix_open(&f);
    tc = f.tc;
    t0 = ty_param(tc, &d, 0);
    t1 = ty_param(tc, &d, 1);
    u8 = ty_prim(tc, P_U8);

    types[0] = t1;
    types[1] = u8;
    {
        TySubst s = { .types = types, .ntypes = 2 };
        CHECK(ty_subst(tc, t0, &s) == t1);
        CHECK(ty_subst(tc, t1, &s) == u8);

        pair[0] = t0;
        pair[1] = t1;
        {
            const Type *want[2] = { t1, u8 };
            CHECK(ty_subst(tc, ty_tuple(tc, pair, 2), &s) == ty_tuple(tc, want, 2));
        }
    }

    fix_close(&f);
}

/* Named lifetime arguments are replaced by position; static, elided and infer
   are identity, as are out-of-range and NULL slots. */
static void region_args(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const Region *r0, *r1, *st, *el, *inf;
    Region probe = { .k = RG_INFER };
    const Region *rgs[1];
    const Type *types[1];
    const Type *t0, *i32;
    const Region *regions[1];

    fix_open(&f);
    tc = f.tc;
    r0 = rg(&f, "a", 0);
    r1 = rg(&f, "b", 0);
    st = region_static(tc);
    el = region_elided(tc);
    inf = tyintern_region(tyctx_intern(tc), &probe);
    t0 = ty_param(tc, &d, 0);
    i32 = ty_prim(tc, P_I32);
    types[0] = i32;
    regions[0] = r1;
    rgs[0] = r1;

    {
        TySubst s = { .types = types, .ntypes = 1, .rgs = regions, .nrgs = 1 };

        CHECK(ty_subst(tc, ty_ref(tc, r0, t0), &s) == ty_ref(tc, r1, i32));
        CHECK(ty_subst(tc, ty_mut(tc, r0, t0), &s) == ty_mut(tc, r1, i32));
        CHECK(ty_subst(tc, ty_slice(tc, r0, t0, false), &s) ==
              ty_slice(tc, r1, i32, false));
        CHECK(ty_subst(tc, ty_slice(tc, r0, t0, true), &s) ==
              ty_slice(tc, r1, i32, true));
        CHECK(ty_subst(tc, ty_str(tc, r0), &s) == ty_str(tc, r1));

        /* Region arguments of an ADT, mixed with type arguments. */
        {
            const Type *args[1] = { t0 };
            const Type *got = ty_subst(tc, ty_adt(tc, &d, args, 1, rgs, 1, NULL, 0), &s);
            const Type *want_args[1] = { i32 };
            CHECK(got == ty_adt(tc, &d, want_args, 1, rgs, 1, NULL, 0));
        }

        /* Documented limits: only RG_NAMED is rewritten. */
        CHECK(ty_subst(tc, ty_ref(tc, st, i32), &s) == ty_ref(tc, st, i32));
        CHECK(ty_subst(tc, ty_ref(tc, el, i32), &s) == ty_ref(tc, el, i32));
        CHECK(ty_subst(tc, ty_ref(tc, inf, i32), &s) == ty_ref(tc, inf, i32));
        CHECK(ty_subst(tc, ty_str(tc, inf), &s) == ty_str(tc, inf));

        /* An index past nrgs, and a NULL slot, leave the name intact. */
        CHECK(ty_subst(tc, ty_ref(tc, r1, i32), &s) == ty_ref(tc, r1, i32));
        {
            const Region *hole[1] = { NULL };
            TySubst sh = { .rgs = hole, .nrgs = 1 };
            CHECK(ty_subst(tc, ty_ref(tc, r0, i32), &sh) == ty_ref(tc, r0, i32));
        }
        /* No rgs array at all. */
        CHECK(ty_subst(tc, ty_ref(tc, r0, i32),
                       &(TySubst){ .types = types, .ntypes = 1 }) == ty_ref(tc, r0, i32));
    }

    fix_close(&f);
}

/* Const-term arguments: CONST_PARAM is rewritten by position, CONST_VAL and
   CONST_NEUTRAL are identity. */
static void const_args(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const ConstTerm *n0, *n1, *v4, *v9, *neut;
    const ConstTerm *consts[1];
    const Type *t0, *i32;
    const Type *types[1];

    fix_open(&f);
    tc = f.tc;
    n0 = cterm_param(tc, &d, 0);
    n1 = cterm_param(tc, &d, 1);
    v4 = cterm_val(tc, 4);
    v9 = cterm_val(tc, 9);
    neut = cterm_neutral(tc, 0xabcdef);
    t0 = ty_param(tc, &d, 0);
    i32 = ty_prim(tc, P_I32);
    types[0] = i32;
    consts[0] = v4;

    {
        TySubst s = { .types = types, .ntypes = 1, .consts = consts, .nconsts = 1 };

        CHECK(ty_subst(tc, ty_array(tc, t0, n0), &s) == ty_array(tc, i32, v4));
        CHECK(ty_subst(tc, ty_vec(tc, t0, n0), &s) == ty_vec(tc, i32, v4));
        CHECK(ty_subst(tc, ty_mask(tc, n0), &s) == ty_mask(tc, v4));

        /* ADT const arguments are substituted alongside types and regions. */
        {
            const Type *args[1] = { t0 };
            const ConstTerm *got = NULL;
            const Type *r = ty_subst(tc, ty_adt(tc, &d, args, 1, NULL, 0,
                                                (const ConstTerm *[]){ n0 }, 1), &s);
            CHECK_EQ_INT(r->kind, TY_ADT);
            CHECK_EQ_INT(r->nct, 1);
            got = r->cargs[0];
            CHECK(got == v4);
            CHECK(r->kids[0] == i32);
        }

        /* Documented limit: CONST_NEUTRAL carries only a normal-form hash and
           is never rewritten, even when a slot exists. */
        CHECK(ty_subst(tc, ty_array(tc, i32, neut), &s) == ty_array(tc, i32, neut));
        CHECK(ty_subst(tc, ty_mask(tc, neut), &s) == ty_mask(tc, neut));
        CHECK(ty_subst(tc, ty_array(tc, i32, v9), &s) == ty_array(tc, i32, v9));

        /* Index past nconsts, NULL slot, and no consts array leave it intact. */
        CHECK(ty_subst(tc, ty_array(tc, i32, n1), &s) == ty_array(tc, i32, n1));
        {
            const ConstTerm *hole[1] = { NULL };
            TySubst sh = { .consts = hole, .nconsts = 1 };
            CHECK(ty_subst(tc, ty_array(tc, i32, n0), &sh) == ty_array(tc, i32, n0));
        }
        CHECK(ty_subst(tc, ty_array(tc, i32, n0), &(TySubst){ 0 }) ==
              ty_array(tc, i32, n0));
    }

    fix_close(&f);
}

/* dyn_ref / dyn_mut / dyn_own keep their kind, bounds, requirement and region,
   while type arguments and the region substitute. */
static void dyn_args(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    int req = 0;
    const Region *r0, *r1;
    const Type *t0, *i32;
    const Type *types[1];
    const Region *regions[1];
    const Type *args[1];

    fix_open(&f);
    tc = f.tc;
    r0 = rg(&f, "a", 0);
    r1 = rg(&f, "b", 0);
    t0 = ty_param(tc, &d, 0);
    i32 = ty_prim(tc, P_I32);
    types[0] = i32;
    regions[0] = r1;
    args[0] = t0;

    {
        TySubst s = { .types = types, .ntypes = 1, .rgs = regions, .nrgs = 1 };

        CHECK(ty_subst(tc, ty_dyn(tc, DYN_REF, &req, args, 1, r0, DB_SEND), &s) ==
              ty_dyn(tc, DYN_REF, &req, (const Type *[]){ i32 }, 1, r1, DB_SEND));
        CHECK(ty_subst(tc, ty_dyn(tc, DYN_MUT, &req, args, 1, r0, DB_SYNC), &s) ==
              ty_dyn(tc, DYN_MUT, &req, (const Type *[]){ i32 }, 1, r1, DB_SYNC));
        CHECK(ty_subst(tc, ty_dyn(tc, DYN_OWN, &req, args, 1, r0, 0), &s) ==
              ty_dyn(tc, DYN_OWN, &req, (const Type *[]){ i32 }, 1, r1, 0));
    }

    fix_close(&f);
}

/* Leaves that carry no parameters come back unchanged, and an empty
   substitution is a structural no-op everywhere. */
static void identity_leaves(void) {
    Fix f;
    TyCtx *tc;
    int d = 0;
    const Type *i32, *u8, *var, *err, *t0, *str;
    const Region *r0;
    const Type *pair[2];
    TySubst empty = { 0 };

    fix_open(&f);
    tc = f.tc;
    i32 = ty_prim(tc, P_I32);
    u8 = ty_prim(tc, P_U8);
    var = ty_var(tc, VK_GENERAL, (Pos){ 0 }, false);
    err = ty_err(tc);
    t0 = ty_param(tc, &d, 0);
    str = ty_str(tc, region_elided(tc));
    r0 = rg(&f, "a", 0);
    pair[0] = i32;
    pair[1] = u8;

    CHECK(ty_subst(tc, i32, &empty) == i32);
    CHECK(ty_subst(tc, var, &empty) == var);
    CHECK(ty_subst(tc, err, &empty) == err);
    CHECK(ty_subst(tc, t0, &empty) == t0);
    CHECK(ty_subst(tc, str, &empty) == str);
    CHECK(ty_subst(tc, ty_ptr(tc, i32), &empty) == ty_ptr(tc, i32));
    CHECK(ty_subst(tc, ty_ref(tc, r0, i32), &empty) == ty_ref(tc, r0, i32));
    CHECK(ty_subst(tc, ty_tuple(tc, pair, 2), &empty) == ty_tuple(tc, pair, 2));
    CHECK(ty_subst(tc, ty_fn(tc, pair, 2, i32, 0), &empty) ==
          ty_fn(tc, pair, 2, i32, 0));
    CHECK(ty_subst(tc, ty_adt(tc, &d, pair, 2, NULL, 0, NULL, 0), &empty) ==
          ty_adt(tc, &d, pair, 2, NULL, 0, NULL, 0));
    CHECK(ty_subst(tc, NULL, &empty) == NULL);

    fix_close(&f);
}

int main(void) {
    option_payload();
    param_by_index();
    nested();
    simultaneous();
    region_args();
    const_args();
    dyn_args();
    identity_leaves();
    TEST_MAIN_END()
}
