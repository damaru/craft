#include "gfix.h"

/* M4a A29: the compiler-provided implementations (req_builtin.c, A19,
   Requirement 10, language §9.8/Q77/Q184, §6.1/Q52, Q179, Q136).

   Copy, Zeroable, Integer and a plain enum's PartialEq/Eq are answered by the
   compiler; no unit may write an implementation of them (that is E506, exercised
   in test_req_coherence).  An abstract leaf is answered from the environment
   and never from structure, which is what the ParamOracle is for. */

typedef struct World {
    Fx fx;
    FxUnit *user;
    Decl box, ncopy, withdrop, color, plain, hat;
    ReqId rcopy, rzero, rint, rpeq;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;
    TyFixDecl *td;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->box = fx_adt(f, "Box", w->user, 1);
    td = tyfix_find(&f->tf, w->box);
    tyfix_field(&f->tf, td, "v", tyfix_tparam(&f->tf, td, 0));   /* Box(T) { v: T } */
    /* A struct that opts out of Copy (pragma(no_copy), Q184). */
    w->ncopy = fx_adt(f, "NoCopy", w->user, 0);
    tyfix_find(&f->tf, w->ncopy)->flags |= ADF_NO_COPY;
    tyfix_field(&f->tf, tyfix_find(&f->tf, w->ncopy), "v", fx_prim(f, P_I32));
    /* A struct that owns a resource. */
    w->withdrop = fx_adt(f, "Res", w->user, 0);
    tyfix_field(&f->tf, tyfix_find(&f->tf, w->withdrop), "h", fx_own(f, fx_prim(f, P_I32)));
    /* An opaque (foreign) declaration. */
    w->hat = fx_decl(f, "Opaque", w->user, DC_ADT, 0);
    w->color = f->tf.color_decl;                /* enum Color { Red, Green, Blue } */
    w->plain = fx_adt(f, "Plain", w->user, 0);
    tyfix_find(&f->tf, w->plain)->flags = ADF_ENUM;   /* enum Plain { A, B } */
    tyfix_variant(&f->tf, tyfix_find(&f->tf, w->plain), "A");
    tyfix_variant(&f->tf, tyfix_find(&f->tf, w->plain), "B");
    w->rcopy = fx_prelude_req(f, PR_COPY, 1);
    w->rzero = fx_prelude_req(f, PR_ZEROABLE, 1);
    w->rint = fx_prelude_req(f, PR_INTEGER, 1);
    w->rpeq = fx_prelude_req(f, PR_PARTIAL_EQ, 1);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* The Copy list of language §9.8 (Q77, Q184): primitives, `ptr`, `gc`, shared
   views, arrays and tuples and structs whose parts are copyable; never `own`,
   `mut`, `slice_mut`, `dyn_mut`, `dyn_own`, a `no_copy` type or one with an
   owned part. */
static void copy_list(void) {
    World w;
    Fx *f;
    const Type *i32;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);

    CHECK(req_builtin(f->g, NULL, PR_COPY, i32));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_ptr(f, i32)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_gc(f, i32)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_ref(f, i32)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_slice(f, i32, false)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_array(f, i32, 4)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_tuple(f, i32, i32, NULL)));
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_ty(f, w.box, i32)));   /* Box(i32) */
    CHECK(req_builtin(f->g, NULL, PR_COPY, fx_ty0(f, w.color)));

    CHECK(!req_builtin(f->g, NULL, PR_COPY, fx_own(f, i32)));
    CHECK(!req_builtin(f->g, NULL, PR_COPY, fx_mut(f, i32)));
    CHECK(!req_builtin(f->g, NULL, PR_COPY, fx_slice(f, i32, true)));
    CHECK(!req_builtin(f->g, NULL, PR_COPY, fx_ty0(f, w.ncopy)));
    CHECK(!req_builtin(f->g, NULL, PR_COPY, fx_ty0(f, w.withdrop)));
    {
        Decl req_decl = fx_wk_decl(f, PR_PARTIAL_EQ);

        CHECK(!req_builtin(f->g, NULL, PR_COPY, ty_dyn(f->tf.tc, DYN_MUT, req_decl,
                                                      (const Type *[]){ i32 }, 1,
                                                      region_elided(f->tf.tc), 0)));
        CHECK(!req_builtin(f->g, NULL, PR_COPY, ty_dyn(f->tf.tc, DYN_OWN, req_decl,
                                                      (const Type *[]){ i32 }, 1,
                                                      region_elided(f->tf.tc), 0)));
        /* A shared borrow of an object is Copy (language §9.8). */
        CHECK(req_builtin(f->g, NULL, PR_COPY, ty_dyn(f->tf.tc, DYN_REF, req_decl,
                                                     (const Type *[]){ i32 }, 1,
                                                     region_elided(f->tf.tc), 0)));
    }

    world_close(&w);
}

/* Integer(T) is exactly the integer and `c_*` types (Q179); Zeroable is
   language §6.1's list. */
static void integer_and_zeroable(void) {
    World w;
    Fx *f;

    world_open(&w);
    f = &w.fx;

    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_I32)));
    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_U8)));
    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_USIZE)));
    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_ISIZE)));
    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_C_INT)));
    CHECK(req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_C_ULONG)));
    CHECK(!req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_BOOL)));
    CHECK(!req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_CHAR)));
    CHECK(!req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_F32)));
    CHECK(!req_builtin(f->g, NULL, PR_INTEGER, fx_prim(f, P_F64)));

    CHECK(req_builtin(f->g, NULL, PR_ZEROABLE, fx_prim(f, P_I32)));
    CHECK(req_builtin(f->g, NULL, PR_ZEROABLE, fx_prim(f, P_BOOL)));
    CHECK(!req_builtin(f->g, NULL, PR_ZEROABLE, fx_own(f, fx_prim(f, P_I32))));

    /* Nothing else is a compiler answer. */
    CHECK(!req_builtin(f->g, NULL, PR_ORD, fx_prim(f, P_I32)));
    CHECK(!req_builtin(f->g, NULL, PR_DROP, fx_prim(f, P_I32)));

    world_close(&w);
}

/* PartialEq/Eq for every plain enum (Q136): the discriminants decide, so an
   enum with a payload is not served by the builtin answer. */
static void plain_enum(void) {
    World w;
    Fx *f;
    TyFixVariant *v;

    world_open(&w);
    f = &w.fx;
    CHECK(req_builtin(f->g, NULL, PR_PARTIAL_EQ, fx_ty0(f, w.color)));
    CHECK(req_builtin(f->g, NULL, PR_EQ, fx_ty0(f, w.color)));
    CHECK(req_builtin(f->g, NULL, PR_PARTIAL_EQ, fx_ty0(f, w.plain)));
    /* A struct is not an enum. */
    CHECK(!req_builtin(f->g, NULL, PR_PARTIAL_EQ, fx_ty0(f, w.box)));
    /* An enum with a payload variant is not plain. */
    v = tyfix_variant(&f->tf, tyfix_find(&f->tf, w.plain), "C");

    tyfix_variant_field(&f->tf, v, fx_prim(f, P_I32));
    CHECK(!req_builtin(f->g, NULL, PR_PARTIAL_EQ, fx_ty0(f, w.plain)));

    world_close(&w);
}

/* Send/Sync come from the hook (M5's structural table); until it is installed
   every concrete type answers yes, and an abstract leaf still does not. */
static void structural(void) {
    World w;
    Fx *f;
    Decl fn;
    const Type *t;

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "g", w.user, DC_FN, 1);
    t = fx_param(f, fn, 0);
    CHECK(req_builtin(f->g, NULL, PR_SEND, fx_ty0(f, w.box)));
    CHECK(!req_builtin(f->g, NULL, PR_SEND, t));

    world_close(&w);
}

/* The domain: which types the compiler answers for.  A user `implement` of one is
   E506 (Requirement 10, decision R3-2). */
static void domain(void) {
    World w;
    Fx *f;
    Decl fn;
    const Type *t;

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "g", w.user, DC_FN, 1);
    t = fx_param(f, fn, 0);

    /* The compiler owns Copy, Zeroable and Integer outright - a blanket
       `implement(T) Copy(T)` is in the domain too. */
    CHECK(req_builtin_domain(f->g, PR_COPY, fx_prim(f, P_I32)));
    CHECK(req_builtin_domain(f->g, PR_COPY, t));
    CHECK(req_builtin_domain(f->g, PR_ZEROABLE, fx_prim(f, P_I32)));
    CHECK(req_builtin_domain(f->g, PR_INTEGER, fx_prim(f, P_BOOL)));
    /* PartialEq/Eq only where a plain enum is. */
    CHECK(req_builtin_domain(f->g, PR_PARTIAL_EQ, fx_ty0(f, w.color)));
    CHECK(!req_builtin_domain(f->g, PR_PARTIAL_EQ, fx_ty0(f, w.box)));
    /* Send/Sync and the rest are not the compiler's to own. */
    CHECK(!req_builtin_domain(f->g, PR_SEND, fx_ty0(f, w.box)));
    CHECK(!req_builtin_domain(f->g, PR_DROP, fx_ty0(f, w.box)));

    world_close(&w);
}

/* The ParamOracle: a TY_PARAM leaf inside ty_is_copy/ty_is_zeroable/
   ty_needs_drop is answered from the environment gen_set_env recorded. */
static void param_oracle(void) {
    World w;
    Fx *f;
    Decl fn;
    const Type *t;
    Env *e;
    FxWhere wh[2];

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "g", w.user, DC_FN, 1);
    t = fx_param(f, fn, 0);

    /* No environment: not Copy, not Zeroable, and it may own a resource. */
    gen_set_env(f->g, NULL);
    CHECK(!ty_is_copy(f->tf.tc, t));
    CHECK(!ty_is_zeroable(f->tf.tc, t));
    CHECK(ty_needs_drop(f->tf.tc, t));

    /* where Copy(T): Copy, not Zeroable, and Copy implies no drop. */
    wh[0] = fx_where(f, w.rcopy, t, NULL);
    e = fx_env(f, wh, 1);
    gen_set_env(f->g, e);
    CHECK(ty_is_copy(f->tf.tc, t));
    CHECK(!ty_is_zeroable(f->tf.tc, t));
    CHECK(!ty_needs_drop(f->tf.tc, t));
    /* And the answer travels into a holder type's structure: Box(T) is Copy
       exactly when T is. */
    CHECK(ty_is_copy(f->tf.tc, fx_ty(f, w.box, t)));
    CHECK(!ty_is_copy(f->tf.tc, fx_ty(f, w.box, fx_own(f, fx_prim(f, P_I32)))));

    /* where Zeroable(T), Copy(T). */
    wh[1] = fx_where(f, w.rzero, t, NULL);
    e = fx_env(f, wh, 2);
    gen_set_env(f->g, e);
    CHECK(ty_is_zeroable(f->tf.tc, t));
    CHECK(ty_is_copy(f->tf.tc, t));

    /* Leaving the body restores the conservative answers. */
    gen_set_env(f->g, NULL);
    CHECK(!ty_is_copy(f->tf.tc, t));

    world_close(&w);
}

int main(void) {
    copy_list();
    integer_and_zeroable();
    plain_enum();
    structural();
    domain();
    param_oracle();
    TEST_MAIN_END();
}
