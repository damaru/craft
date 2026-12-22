#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C12: dyn_reborrow_type (dynobj_reborrow.c; generics.md §5, Q135,
   Q154; Requirement 24).

   `&d` on a dyn_ref, dyn_mut(a, R) or dyn_own(R) place yields dyn_ref(b, R);
   `^d` on dyn_mut(a, R) or dyn_own(R) yields dyn_mut(b, R); `^` on a dyn_ref
   is not a type result (NULL; E003 at the caller).  The built ty_dyn keeps
   the requirement, its type arguments and the Send/Sync bound bits, with the
   region `b` (or elided when b is NULL). */

static void reborrow_table(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    Decl reqd, pt;
    const Type *pt_ty, *kids[1], *d, *got;
    const Region *a, *b;
    uint32_t i;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    r = fx_req(&fx, "Shape", u, 1, (ReqId)0);
    reqd = ((const Req *)req_get(fx.g, r))->def;
    pt = fx_adt(&fx, "Point", u, 0);
    pt_ty = fx_ty0(&fx, pt);
    kids[0] = pt_ty;
    a = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    b = region_named(fx.tf.tc, intern(fx.tf.names, "b", 1), 1);

    for (i = 0; i < 3; i++) {
        DynKind k = (DynKind)i;
        uint8_t bits = (k == DYN_OWN) ? (DB_SEND | DB_SYNC) : (uint8_t)DB_SYNC;

        d = ty_dyn(fx.tf.tc, k, reqd, kids, 1, a, bits);

        /* `&d` yields dyn_ref(b, R), keeping the bits and the type args. */
        got = dyn_reborrow_type(fx.g, d, false, b);
        CHECK(got != NULL);
        if (got) {
            CHECK_EQ_INT(got->kind, TY_DYN);
            CHECK_EQ_INT(got->aux & 3, DYN_REF);
            CHECK_EQ_INT(got->aux >> 2, bits);
            CHECK(got->decl == reqd);
            CHECK(got->rg == b);
            CHECK_EQ_INT(got->n, 1);
            CHECK(got->kids && got->kids[0] == pt_ty);
        }

        /* `^d` yields dyn_mut(b, R) for dyn_mut and dyn_own; dyn_ref is NULL
           (E003 at the caller). */
        got = dyn_reborrow_type(fx.g, d, true, b);
        if (k == DYN_REF) {
            CHECK(got == NULL);
        } else {
            CHECK(got != NULL);
            if (got) {
                CHECK_EQ_INT(got->kind, TY_DYN);
                CHECK_EQ_INT(got->aux & 3, DYN_MUT);
                CHECK_EQ_INT(got->aux >> 2, bits);
                CHECK(got->decl == reqd);
                CHECK(got->rg == b);
                CHECK(got->kids && got->kids[0] == pt_ty);
            }
        }
    }

    /* A NULL region elides `b`; a non-dyn type has no reborrow type. */
    d = ty_dyn(fx.tf.tc, DYN_MUT, reqd, NULL, 0, a, 0);
    got = dyn_reborrow_type(fx.g, d, false, NULL);
    CHECK(got != NULL && got->kind == TY_DYN && (got->aux & 3) == DYN_REF &&
          got->rg == region_elided(fx.tf.tc));
    CHECK(dyn_reborrow_type(fx.g, pt_ty, false, b) == NULL);
    CHECK(dyn_reborrow_type(fx.g, pt_ty, true, b) == NULL);
    CHECK(dyn_reborrow_type(fx.g, NULL, false, b) == NULL);

    /* Chained reborrows: dyn_own -> dyn_ref, then `&` again stays dyn_ref;
       dyn_own -> dyn_mut, then `^` stays dyn_mut. */
    d = ty_dyn(fx.tf.tc, DYN_OWN, reqd, NULL, 0, region_static(fx.tf.tc), DB_SEND);
    got = dyn_reborrow_type(fx.g, d, false, b);
    CHECK(got && (got->aux & 3) == DYN_REF);
    if (got) {
        const Type *g2 = dyn_reborrow_type(fx.g, got, false, a);

        CHECK(g2 && (g2->aux & 3) == DYN_REF && g2->rg == a);
        CHECK(dyn_reborrow_type(fx.g, got, true, a) == NULL);
    }
    got = dyn_reborrow_type(fx.g, d, true, b);
    CHECK(got && (got->aux & 3) == DYN_MUT && (got->aux >> 2) == DB_SEND);
    if (got) {
        const Type *g2 = dyn_reborrow_type(fx.g, got, true, a);

        CHECK(g2 && (g2->aux & 3) == DYN_MUT && g2->rg == a);
    }
    fx_free(&fx);
}

int main(void) {
    reborrow_table();
    TEST_MAIN_END();
}
