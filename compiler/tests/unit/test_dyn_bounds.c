#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C11: dyn_parse_bounds (dynobj_bounds.c; generics.md §5, Q135, Q154).

   `R + Send + Sync + a` is parsed into M3's DB_SEND / DB_SYNC bits and the
   lifetime bound `a` (`outlives`).  The principal requirement R is not in the
   bound list; an unrelated requirement contributes no bit; no lifetime bound
   leaves `outlives` NULL. */

static void bits_and_lifetime(void) {
    Fx fx;
    FxUnit *u;
    ReqId send, sync, other;
    const Region *a;
    DynBounds b;
    ReqId ids[2];

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    send = fx_prelude_req(&fx, PR_SEND, 1);
    sync = fx_prelude_req(&fx, PR_SYNC, 1);
    other = fx_req(&fx, "Other", u, 1, (ReqId)0);
    CHECK(send && sync && other);
    a = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);

    /* No bounds: no bits, no lifetime. */
    b = dyn_parse_bounds(fx.g, NULL, 0, NULL);
    CHECK_EQ_INT(b.bits, 0);
    CHECK(b.outlives == NULL);

    /* Send alone. */
    ids[0] = send;
    b = dyn_parse_bounds(fx.g, ids, 1, NULL);
    CHECK_EQ_INT(b.bits, DB_SEND);
    CHECK(b.outlives == NULL);

    /* Sync alone. */
    ids[0] = sync;
    b = dyn_parse_bounds(fx.g, ids, 1, NULL);
    CHECK_EQ_INT(b.bits, DB_SYNC);

    /* Send + Sync + a: both bits and the bound region. */
    ids[0] = send;
    ids[1] = sync;
    b = dyn_parse_bounds(fx.g, ids, 2, a);
    CHECK_EQ_INT(b.bits, DB_SEND | DB_SYNC);
    CHECK(b.outlives == a);

    /* The order of the bounds does not matter. */
    ids[0] = sync;
    ids[1] = send;
    b = dyn_parse_bounds(fx.g, ids, 2, a);
    CHECK_EQ_INT(b.bits, DB_SEND | DB_SYNC);
    CHECK(b.outlives == a);

    /* A requirement that is not Send/Sync contributes no bit; the lifetime
       bound still comes through. */
    ids[0] = other;
    b = dyn_parse_bounds(fx.g, ids, 1, a);
    CHECK_EQ_INT(b.bits, 0);
    CHECK(b.outlives == a);

    /* A bound list with an unknown id is ignored, not read. */
    ids[0] = 0;
    b = dyn_parse_bounds(fx.g, ids, 1, NULL);
    CHECK_EQ_INT(b.bits, 0);
    fx_free(&fx);
}

int main(void) {
    bits_and_lifetime();
    TEST_MAIN_END();
}
