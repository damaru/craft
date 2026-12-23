#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C11: dyn_vtable (dynobj_vtable.c; generics.md §5, Q135, Q154).

   R(payload) is resolved with req_resolve; the vtable has one entry per
   operation in operation order, each with the operation's receiver mode and
   the bound function the implementation names, and `has_drop` records whether
   the payload has a `Drop` implementation.  No implementation -> NULL. */

static ReqOp *add_op(Fx *f, ReqId id, const char *name, SelfMode self, const Type *sig) {
    Req *r = (Req *)req_get(f->g, id);
    uint32_t idx = r->nops;

    fx_req_add_op(f, id, name, sig);
    r = (Req *)req_get(f->g, id);
    r->ops[idx].self = self;
    return &r->ops[idx];
}

static void entries_and_drop(void) {
    Fx fx;
    FxUnit *u;
    ReqId r, drop;
    Decl reqd, pt, f0, f1, f2;
    const Type *t, *pt_ty, *i32;
    const Type *ref_t[1], *mut_t[2], *own_t[1];
    SatId sid;
    Vtable *vt;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    i32 = fx_prim(&fx, P_I32);
    pt = fx_adt(&fx, "Point", u, 0);
    pt_ty = fx_ty0(&fx, pt);
    reqd = NULL;
    /* `Shape`: three operations, in this order: ref, mut (with a second
       parameter), own. */
    r = fx_req(&fx, "Shape", u, 1, (ReqId)0);
    reqd = ((const Req *)req_get(fx.g, r))->def;
    t = fx_param(&fx, reqd, 0);
    ref_t[0] = fx_ref(&fx, t);
    (void)add_op(&fx, r, "area", SELF_REF, ty_fn(fx.tf.tc, ref_t, 1, i32, 0));
    mut_t[0] = fx_mut(&fx, t);
    mut_t[1] = i32;
    (void)add_op(&fx, r, "grow", SELF_MUT, ty_fn(fx.tf.tc, mut_t, 2, i32, 0));
    own_t[0] = fx_own(&fx, t);
    (void)add_op(&fx, r, "into", SELF_OWN, ty_fn(fx.tf.tc, own_t, 1, i32, 0));

    /* No implementation yet -> NULL. */
    CHECK(dyn_vtable(fx.g, NULL, r, pt_ty) == NULL);

    sid = fx_sat0(&fx, r, u, &pt_ty, 1);
    f0 = fx_decl(&fx, "area_fn", u, DC_FN, 0);
    f1 = fx_decl(&fx, "grow_fn", u, DC_FN, 0);
    f2 = fx_decl(&fx, "into_fn", u, DC_FN, 0);
    /* Binds recorded out of order: the vtable still follows operation order. */
    fx_sat_bind(&fx, sid, 2, f2);
    fx_sat_bind(&fx, sid, 0, f0);
    fx_sat_bind(&fx, sid, 1, f1);

    vt = dyn_vtable(fx.g, NULL, r, pt_ty);
    CHECK(vt != NULL);
    if (!vt) {
        fx_free(&fx);
        return;
    }
    CHECK(vt->req == r);
    CHECK(vt->payload == pt_ty);
    CHECK(vt->sat == sat_get(fx.g, sid));
    CHECK_EQ_INT(vt->n, 3);
    CHECK_EQ_INT(vt->ents[0].op, 0);
    CHECK_EQ_INT(vt->ents[1].op, 1);
    CHECK_EQ_INT(vt->ents[2].op, 2);
    CHECK_EQ_INT(vt->ents[0].self, SELF_REF);
    CHECK_EQ_INT(vt->ents[1].self, SELF_MUT);
    CHECK_EQ_INT(vt->ents[2].self, SELF_OWN);
    CHECK(vt->ents[0].fn == f0);
    CHECK(vt->ents[1].fn == f1);
    CHECK(vt->ents[2].fn == f2);
    CHECK(!vt->has_drop);

    /* A payload with a Drop implementation sets the drop flag. */
    drop = fx_prelude_req(&fx, PR_DROP, 1);
    CHECK(drop != 0);
    (void)fx_sat0(&fx, drop, u, &pt_ty, 1);
    vt = dyn_vtable(fx.g, NULL, r, pt_ty);
    CHECK(vt != NULL && vt->has_drop);

    /* Another payload with no implementation: NULL. */
    {
        Decl other = fx_adt(&fx, "Blob", u, 0);

        CHECK(dyn_vtable(fx.g, NULL, r, fx_ty0(&fx, other)) == NULL);
    }

    /* A protocol of the environment is not a table implementation: a
       concrete payload still has no vtable. */
    {
        ReqId r2 = fx_req(&fx, "Other", u, 1, (ReqId)0);
        Decl od = ((const Req *)req_get(fx.g, r2))->def;
        const Type *ot = fx_param(&fx, od, 0);
        FxWhere wh[1];
        Env *e;

        wh[0] = fx_where(&fx, r2, ot, NULL);
        e = fx_env(&fx, wh, 1);
        (void)fx_sat0(&fx, r2, u, &pt_ty, 1);
        CHECK(dyn_vtable(fx.g, e, r2, pt_ty) != NULL);
        CHECK(dyn_vtable(fx.g, NULL, r2, fx_ty0(&fx, fx_adt(&fx, "Other2", u, 0))) == NULL);
    }
    fx_free(&fx);
}

static void empty_requirement(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    Decl pt;
    const Type *pt_ty;
    SatId sid;
    Vtable *vt;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    pt = fx_adt(&fx, "Point", u, 0);
    pt_ty = fx_ty0(&fx, pt);
    r = fx_req(&fx, "Marker", u, 1, (ReqId)0);
    sid = fx_sat0(&fx, r, u, &pt_ty, 1);
    vt = dyn_vtable(fx.g, NULL, r, pt_ty);
    CHECK(vt != NULL);
    if (vt) {
        CHECK_EQ_INT(vt->n, 0);
        CHECK(vt->ents == NULL);
        CHECK(vt->sat == sat_get(fx.g, sid));
    }
    /* Not a protocol id: NULL. */
    CHECK(dyn_vtable(fx.g, NULL, 0, pt_ty) == NULL);
    fx_free(&fx);
}

int main(void) {
    entries_and_drop();
    empty_requirement();
    TEST_MAIN_END();
}
