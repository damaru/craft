#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C09: object safety of requirements (dynobj_safe.c; generics.md §5,
   Q135, Q154; Requirement 24).

   `dyn_object_safe` accepts a requirement `R(T)` whose every operation is
   receiver-only in T, with lifetime parameters allowed and no own type/const
   parameters or requirement constraints; `PartialEq`-shaped operations,
   operations with their own type parameter or constraint, and requirements
   that are not single-type-parameter are refused with the ObjWhy code.
   `dyn_consumes` is true exactly for a `self: own` call through `dyn_own`. */

static ReqOp *add_op(Fx *f, ReqId id, const char *name, SelfMode self, const Type *sig) {
    Req *r = (Req *)req_get(f->g, id);
    uint32_t idx = r->nops;

    fx_req_add_op(f, id, name, sig);
    r = (Req *)req_get(f->g, id);
    r->ops[idx].self = self;
    return &r->ops[idx];
}

/* Give operation `idx` of `id` its own generics: `nparams` parameters of
   `kind`, and `nwhere` requirement constraints. */
static void op_gen(Fx *f, ReqId id, uint32_t idx, uint32_t nparams, GParamKind kind,
                   uint32_t nwhere) {
    Req *r = (Req *)req_get(f->g, id);
    Generics *gen = fx_alloc(f, sizeof *gen);

    memset(gen, 0, sizeof *gen);
    if (nparams) {
        GParam *gp = fx_alloc(f, nparams * sizeof *gp);

        memset(gp, 0, nparams * sizeof *gp);
        for (uint32_t i = 0; i < nparams; i++) {
            gp[i].kind = kind;
            gp[i].name = intern(f->tf.names, kind == GP_LIFETIME ? "a" : "U", 1);
        }
        gen->params = gp;
        gen->nparams = nparams;
    }
    if (nwhere) {
        Pred *ps = fx_alloc(f, nwhere * sizeof *ps);

        memset(ps, 0, nwhere * sizeof *ps);
        for (uint32_t i = 0; i < nwhere; i++) {
            ps[i].req = id;               /* any requirement; safety only counts it */
            ps[i].at = f->tf.at;
        }
        gen->where = ps;
        gen->nwhere = nwhere;
    }
    r->ops[idx].gen = *gen;
}

static void receiver_only_is_safe(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    const Type *t, *i32, *b;
    const Type *ref_t[1], *mut_ty[2], *own_t[1], *ok_sig;
    uint32_t bad = 99;
    ObjWhy why = OBJ_OWN_PARAMS;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    i32 = fx_prim(&fx, P_I32);
    b = fx_prim(&fx, P_BOOL);
    /* A Writer-shaped requirement: `write(self: mut(T), n: i32) -> i32` and
       `flush(self: ref(T)) -> bool`. */
    r = fx_req(&fx, "Writer", u, 1, (ReqId)0);
    t = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    mut_ty[0] = fx_mut(&fx, t);
    mut_ty[1] = i32;
    ok_sig = ty_fn(fx.tf.tc, mut_ty, 2, i32, 0);
    (void)add_op(&fx, r, "write", SELF_MUT, ok_sig);
    ref_t[0] = fx_ref(&fx, t);
    ok_sig = ty_fn(fx.tf.tc, ref_t, 1, b, 0);
    (void)add_op(&fx, r, "flush", SELF_REF, ok_sig);
    /* An own-receiver operation is equally receiver-only. */
    own_t[0] = fx_own(&fx, t);
    ok_sig = ty_fn(fx.tf.tc, own_t, 1, i32, 0);
    (void)add_op(&fx, r, "consume", SELF_OWN, ok_sig);

    CHECK(dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_OK);
    CHECK_EQ_INT(bad, 0);

    /* A lifetime parameter of an operation is exempt (Q154): the erased
       lifetime never reaches the vtable. */
    {
        const Type *sig = ty_fn(fx.tf.tc, ref_t, 1, fx_prim(&fx, P_I32), 0);

        (void)add_op(&fx, r, "tag", SELF_REF, sig);
        op_gen(&fx, r, 3, 1, GP_LIFETIME, 0);
        CHECK(dyn_object_safe(fx.g, r, &bad, &why));
    }
    fx_free(&fx);
}

static void partial_eq_is_not_safe(void) {
    Fx fx;
    FxUnit *u;
    ReqId r, r2;
    const Type *t, *b;
    const Type *refs[2], *ret_t[1];
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    b = fx_prim(&fx, P_BOOL);
    /* `fn equals(self: ref(T), other: ref(T)) -> bool` (PartialEq's shape):
       T appears in a non-receiver parameter. */
    r = fx_req(&fx, "Peq", u, 1, (ReqId)0);
    t = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    refs[0] = fx_ref(&fx, t);
    refs[1] = fx_ref(&fx, t);
    (void)add_op(&fx, r, "equals", SELF_REF, ty_fn(fx.tf.tc, refs, 2, b, 0));
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_T_NOT_RECEIVER);
    CHECK_EQ_INT(bad, 0);

    /* `fn add(self: ref(T)) -> T`: T in the result. */
    r2 = fx_req(&fx, "Add2", u, 1, (ReqId)0);
    t = fx_param(&fx, ((const Req *)req_get(fx.g, r2))->def, 0);
    ret_t[0] = fx_ref(&fx, t);
    (void)add_op(&fx, r2, "add", SELF_REF, ty_fn(fx.tf.tc, ret_t, 1, t, 0));
    CHECK(!dyn_object_safe(fx.g, r2, &bad, &why));
    CHECK_EQ_INT(why, OBJ_T_NOT_RECEIVER);
    CHECK_EQ_INT(bad, 0);
    fx_free(&fx);
}

static void own_params_and_constraints(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    const Type *t, *i32;
    const Type *ref_t[1];
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    i32 = fx_prim(&fx, P_I32);
    r = fx_req(&fx, "M", u, 1, (ReqId)0);
    t = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    ref_t[0] = fx_ref(&fx, t);
    (void)add_op(&fx, r, "f", SELF_REF, ty_fn(fx.tf.tc, ref_t, 1, i32, 0));

    /* Own type parameter on the operation. */
    op_gen(&fx, r, 0, 1, GP_TYPE, 0);
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_OWN_PARAMS);
    CHECK_EQ_INT(bad, 0);

    /* Own `const` parameter on the operation. */
    op_gen(&fx, r, 0, 1, GP_CONST, 0);
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_OWN_PARAMS);

    /* Own requirement constraint on the operation (second operation is the
       offending one, so bad_op names it). */
    op_gen(&fx, r, 0, 0, GP_TYPE, 0);
    (void)add_op(&fx, r, "g", SELF_REF, ty_fn(fx.tf.tc, ref_t, 1, i32, 0));
    op_gen(&fx, r, 1, 0, GP_TYPE, 1);
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_OWN_CONSTRAINT);
    CHECK_EQ_INT(bad, 1);

    /* A requirement-level `const` parameter is the requirement's own failure,
       not an operation's (MC-5): OBJ_REQ_CONST_PARAM names it. */
    r = fx_req(&fx, "Fixed", u, 1, (ReqId)0);
    {
        Req *qr = (Req *)req_get(fx.g, r);
        Generics *gen = fx_alloc(&fx, sizeof *gen);
        GParam *gp = fx_alloc(&fx, 2 * sizeof *gp);

        *gen = qr->gen;
        gp[0] = gen->params[0];
        memset(&gp[1], 0, sizeof gp[1]);
        gp[1].kind = GP_CONST;
        gp[1].name = intern(fx.tf.names, "N", 1);
        gp[1].cty = i32;
        gen->params = gp;
        gen->nparams = 2;
        qr->gen = *gen;
    }
    t = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    ref_t[0] = fx_ref(&fx, t);
    (void)add_op(&fx, r, "f", SELF_REF, ty_fn(fx.tf.tc, ref_t, 1, i32, 0));
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_REQ_CONST_PARAM);
    fx_free(&fx);
}

static void two_param_req_and_receiver_shape(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    const Type *t0, *t1, *i32, *p[2];
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    i32 = fx_prim(&fx, P_I32);
    /* `Two(T: type, U: type)`: not a single type-parameter requirement. */
    r = fx_req(&fx, "Two", u, 2, (ReqId)0);
    t0 = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    t1 = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 1);
    p[0] = fx_ref(&fx, t0);
    p[1] = fx_ref(&fx, t1);
    (void)add_op(&fx, r, "f", SELF_REF, ty_fn(fx.tf.tc, p, 1, i32, 0));
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_MULTI_PARAM_REQ);

    /* `self: T` by value is not one of the three receiver modes. */
    r = fx_req(&fx, "ByVal", u, 1, (ReqId)0);
    t0 = fx_param(&fx, ((const Req *)req_get(fx.g, r))->def, 0);
    p[0] = t0;
    (void)add_op(&fx, r, "f", SELF_VAL, ty_fn(fx.tf.tc, p, 1, i32, 0));
    CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
    CHECK_EQ_INT(why, OBJ_T_NOT_RECEIVER);

    /* A receiver that is not `T` itself (`self: ref(i32)`). */
    p[0] = fx_ref(&fx, i32);
    (void)add_op(&fx, r, "g", SELF_REF, ty_fn(fx.tf.tc, p, 1, i32, 0));
    /* f is still the first failure; replace it with a good method to reach g. */
    {
        Req *q = (Req *)req_get(fx.g, r);

        q->ops[0].self = SELF_REF;
        q->ops[0].sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref(&fx, t0) }, 1, i32, 0);
        CHECK(!dyn_object_safe(fx.g, r, &bad, &why));
        CHECK_EQ_INT(why, OBJ_T_NOT_RECEIVER);
        CHECK_EQ_INT(bad, 1);
        q->ops[1].sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref(&fx, t0) }, 1, i32, 0);
        CHECK(dyn_object_safe(fx.g, r, &bad, &why));
        CHECK(!dyn_object_safe(fx.g, 0, &bad, &why));   /* 0 is not a requirement */
    }
    fx_free(&fx);
}

static void consumes_table(void) {
    CHECK(dyn_consumes(DYN_OWN, SELF_OWN));
    CHECK(!dyn_consumes(DYN_OWN, SELF_REF));
    CHECK(!dyn_consumes(DYN_OWN, SELF_MUT));
    CHECK(!dyn_consumes(DYN_REF, SELF_OWN));
    CHECK(!dyn_consumes(DYN_MUT, SELF_OWN));
}

int main(void) {
    receiver_only_is_safe();
    partial_eq_is_not_safe();
    own_params_and_constraints();
    two_param_req_and_receiver_shape();
    consumes_table();
    TEST_MAIN_END();
}
