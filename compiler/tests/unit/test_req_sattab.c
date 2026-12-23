#include "gfix.h"

/* M4a A24a: the implementation table (sattab.c, A10, Key decision 3).

   An implementation is filed under the head of its first argument after stripping
   the transparent wrappers (ref, mut, own, gc, []T, slice_mut, [N]T), so
   `Iterator` over `mut(a, VecIter(a, T))` reaches the `VecIter` bucket;
   `sattab_candidates` always scans the headless (WILD) bucket afterwards, where
   a parameter, a tuple, `ptr`, a function type or `dyn_*` first argument lives.
   Order is insertion order - the table is not sorted, so a diagnostic does not
   depend on a hash layout (Requirement 31). */

static void buckets(void) {
    Fx fx;
    FxUnit *u;
    Decl vec;
    ReqId r;
    const Type *t;
    const Type *args[2];
    SatId ids[6];
    SatList l;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    r = fx_req(&fx, "R", u, 1, (ReqId)0);
    t = fx_param(&fx, fx_sat_decl(&fx, u, 1), 0);

    /* R(Vec(t)) */
    args[0] = fx_ty(&fx, vec, t);
    ids[0] = fx_sat0(&fx, r, u, args, 1);
    /* R(mut(a, Vec(t))) - the same bucket after stripping `mut` */
    args[0] = fx_mut(&fx, fx_ty(&fx, vec, t));
    ids[1] = fx_sat0(&fx, r, u, args, 1);
    /* R(i32) and R(ref(a, i32)) - the primitive bucket */
    args[0] = fx_prim(&fx, P_I32);
    ids[2] = fx_sat0(&fx, r, u, args, 1);
    args[0] = fx_ref(&fx, fx_prim(&fx, P_I32));
    ids[3] = fx_sat0(&fx, r, u, args, 1);
    /* R(T) - headless */
    args[0] = t;
    ids[4] = fx_sat0(&fx, r, u, args, 1);
    /* R((i32, i32)) - headless */
    args[0] = fx_tuple(&fx, fx_prim(&fx, P_I32), fx_prim(&fx, P_I32), NULL);
    ids[5] = fx_sat0(&fx, r, u, args, 1);

    CHECK_EQ_INT(sattab_count(fx.g), 6);
    CHECK(sat_get(fx.g, ids[0])->id == ids[0]);

    /* Vec(i32): the Vec bucket (both wrapped and unwrapped) then WILD. */
    l = sattab_candidates(fx.g, r, fx_ty(&fx, vec, fx_prim(&fx, P_I32)));
    CHECK_EQ_INT(l.n, 4);
    CHECK(l.ids[0] == ids[0]);
    CHECK(l.ids[1] == ids[1]);
    CHECK(l.ids[2] == ids[4]);
    CHECK(l.ids[3] == ids[5]);

    /* i32: the primitive bucket, again with the stripped `ref`, then WILD. */
    l = sattab_candidates(fx.g, r, fx_prim(&fx, P_I32));
    CHECK_EQ_INT(l.n, 4);
    CHECK(l.ids[0] == ids[2]);
    CHECK(l.ids[1] == ids[3]);
    CHECK(l.ids[2] == ids[4]);

    /* An abstract first argument has no head: only WILD. */
    l = sattab_candidates(fx.g, r, t);
    CHECK_EQ_INT(l.n, 2);
    CHECK(l.ids[0] == ids[4]);
    CHECK(l.ids[1] == ids[5]);

    /* A type nothing implements: no bucket, no WILD entry for it. */
    l = sattab_candidates(fx.g, r, fx_prim(&fx, P_U8));
    CHECK_EQ_INT(l.n, 2);                       /* the two headless ones */

    /* `sattab_of_req` is every implementation of the protocol, in insert
     * order (coherence uses it when the new first argument has no head). */
    l = sattab_of_req(fx.g, r);
    CHECK_EQ_INT(l.n, 6);
    CHECK(l.ids[0] == ids[0]);
    CHECK(l.ids[5] == ids[5]);

    /* Another protocol has its own buckets. */
    {
        ReqId r2 = fx_req(&fx, "S", u, 1, (ReqId)0);

        l = sattab_candidates(fx.g, r2, fx_ty(&fx, vec, fx_prim(&fx, P_I32)));
        CHECK_EQ_INT(l.n, 0);
        CHECK_EQ_INT(sattab_of_req(fx.g, r2).n, 0);
    }

    fx_free(&fx);
}

/* `ptr(T)`, `str` and the builtin number types are tags, not heads: `ptr(i32)`
   and `ptr(u8)` share the PTR tag, so the bucket is a coarse filter and
   dispatch's `ty_match` makes the final decision.  (A declaration's bucket is
   exact, which is what matters for the common case.) */
static void builtins(void) {
    Fx fx;
    FxUnit *u;
    ReqId r;
    const Type *p;
    SatId id;
    SatList l;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    r = fx_req(&fx, "R", u, 1, (ReqId)0);

    p = fx_ptr(&fx, fx_prim(&fx, P_I32));
    id = fx_sat0(&fx, r, u, (const Type *[]){ p }, 1);
    l = sattab_candidates(fx.g, r, fx_ptr(&fx, fx_prim(&fx, P_I32)));
    CHECK_EQ_INT(l.n, 1);
    CHECK(l.ids[0] == id);
    l = sattab_candidates(fx.g, r, fx_ptr(&fx, fx_prim(&fx, P_U8)));
    CHECK_EQ_INT(l.n, 1);                       /* same tag; ty_match rejects it */
    {
        Subst sb;

        subst_init(&sb, fx.ar);
        CHECK(!ty_match(fx.tf.tc, p, fx_ptr(&fx, fx_prim(&fx, P_U8)), sat_get(fx.g, id)->def,
                        &sb));
    }

    fx_free(&fx);
}

int main(void) {
    buckets();
    builtins();
    TEST_MAIN_END();
}
