#include "gfix.h"

/* M4a A23b: rules.md B.5 for a generic bound function (sigbind.c, A09).

   `implement(T: type) PartialEq(Vec(T)) { const equals = vec_equals; }` binds
   `vec_equals(U: type, a: ref(Vec(U)), b: ref(Vec(U)))`: the bound function
   brings its own parameters, which are "instantiated with the implementation's
   parameters".  So the bound function's parameters are the flexible side and
   everything the operation signature mentions - the protocol's parameters,
   already substituted, and the operation's own - is rigid.  The lifetime half
   of Q154 is M5's; here regions are ignored. */

/* Hash.hash(H, x) against hash_key(U, x): the bound function's U is the
   protocol's H. */
static void by_position(void) {
    Fx fx;
    FxUnit *u;
    Decl req, op, fn;
    const Type *h, *uu, *u64, *str, *op_sig, *fn_sig;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    req = fx_decl(&fx, "Hash", u, DC_REQ, 1);
    op = fx_decl(&fx, "hash", u, DC_REQ, 1);
    fn = fx_decl(&fx, "hash_key", u, DC_FN, 1);
    h = fx_param(&fx, req, 0);
    uu = fx_param(&fx, fn, 0);
    u64 = fx_prim(&fx, P_U64);
    str = fx.tf.str;

    /* fn(h: ref(H), x: ref(str)) -> u64  vs  fn(h: ref(U), x: ref(str)) -> u64 */
    op_sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref(&fx, h), fx_ref(&fx, str) }, 2, u64, 0);
    fn_sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref(&fx, uu), fx_ref(&fx, str) }, 2, u64, 0);

    subst_init(&out, fx.ar);
    CHECK(sig_bind_generic(fx.tf.tc, op_sig, fn_sig, fn, &out));
    CHECK(subst_get(&out, fn, 0) != NULL);
    CHECK(subst_get(&out, fn, 0)->ty == h);

    (void)op;
    fx_free(&fx);
}

/* `Vec(T).equals` matched one way: the bound function repeats its parameter,
   and the operation's own parameter is rigid. */
static void vec_equals(void) {
    Fx fx;
    FxUnit *u;
    Decl req, fn, vec;
    const Type *t, *uu, *bool_ty, *op_sig, *fn_sig;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    req = fx_decl(&fx, "PartialEq", u, DC_REQ, 1);
    vec = fx_adt(&fx, "Vec", u, 1);
    fn = fx_decl(&fx, "vec_equals", u, DC_FN, 1);
    t = fx_param(&fx, req, 0);
    uu = fx_param(&fx, fn, 0);
    bool_ty = fx_prim(&fx, P_BOOL);

    op_sig = ty_fn(fx.tf.tc,
                   (const Type *[]){ fx_ref(&fx, fx_ty(&fx, vec, t)),
                                     fx_ref(&fx, fx_ty(&fx, vec, t)) },
                   2, bool_ty, 0);
    fn_sig = ty_fn(fx.tf.tc,
                   (const Type *[]){ fx_ref(&fx, fx_ty(&fx, vec, uu)),
                                     fx_ref(&fx, fx_ty(&fx, vec, uu)) },
                   2, bool_ty, 0);
    subst_init(&out, fx.ar);
    CHECK(sig_bind_generic(fx.tf.tc, op_sig, fn_sig, fn, &out));
    CHECK(subst_get(&out, fn, 0) != NULL);
    CHECK(subst_get(&out, fn, 0)->ty == t);

    /* A bound function that only works for one parameter value is rejected: it
       is not "instantiated with the implementation's parameters". */
    {
        const Type *i32 = fx_prim(&fx, P_I32);
        const Type *bad = ty_fn(fx.tf.tc,
                                (const Type *[]){ fx_ref(&fx, fx_ty(&fx, vec, i32)),
                                                  fx_ref(&fx, fx_ty(&fx, vec, i32)) },
                                2, bool_ty, 0);

        subst_init(&out, fx.ar);
        CHECK(!sig_bind_generic(fx.tf.tc, op_sig, bad, fn, &out));
    }

    /* The position and the kind must match: a swapped pair is rejected. */
    {
        const Type *swapped = ty_fn(fx.tf.tc,
                                    (const Type *[]){ fx_ref(&fx, fx_ty(&fx, vec, uu)),
                                                      fx_own(&fx, fx_ty(&fx, vec, uu)) },
                                    2, bool_ty, 0);

        subst_init(&out, fx.ar);
        CHECK(!sig_bind_generic(fx.tf.tc, op_sig, swapped, fn, &out));
    }

    fx_free(&fx);
}

/* Regions are ignored here (Q154's elision and renaming is M5's over the pairs
   M4 records). */
static void regions_ignored(void) {
    Fx fx;
    FxUnit *u;
    Decl req, fn;
    const Type *t, *uu, *void_ty, *op_sig, *fn_sig;
    const Region *ra, *rb;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    req = fx_decl(&fx, "Deref", u, DC_REQ, 1);
    fn = fx_decl(&fx, "deref_impl", u, DC_FN, 1);
    t = fx_param(&fx, req, 0);
    uu = fx_param(&fx, fn, 0);
    void_ty = fx_prim(&fx, P_VOID);
    ra = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    rb = region_named(fx.tf.tc, intern(fx.tf.names, "b", 1), 1);

    op_sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref_r(&fx, ra, t) }, 1, void_ty, 0);
    fn_sig = ty_fn(fx.tf.tc, (const Type *[]){ fx_ref_r(&fx, rb, uu) }, 1, void_ty, 0);
    subst_init(&out, fx.ar);
    CHECK(sig_bind_generic(fx.tf.tc, op_sig, fn_sig, fn, &out));
    CHECK(subst_get(&out, fn, 0) != NULL);
    CHECK(subst_get(&out, fn, 0)->ty == t);

    fx_free(&fx);
}

int main(void) {
    by_position();
    vec_equals();
    regions_ignored();
    TEST_MAIN_END();
}
