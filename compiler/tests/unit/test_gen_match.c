#include "gfix.h"

/* M4a A23a: one-way matching for dispatch (tyops_match.c, A08, rules.md H.4).

   The pattern is an implementation's argument tuple: its owner's parameters bind
   once and a repeat must agree after `shape`; every other parameter is rigid
   and equals only itself.  An inference variable on the right matches and binds
   nothing, so dispatch can still see the candidate that would improve it. */

static void binds_once(void) {
    Fx fx;
    FxUnit *u;
    Decl pair, sat;
    const Type *t, *pat, *ty;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    pair = fx_adt(&fx, "Pair", u, 2);
    sat = fx_sat_decl(&fx, u, 1);
    t = fx_param(&fx, sat, 0);
    pat = fx_ty(&fx, pair, t, t);

    subst_init(&out, fx.ar);
    ty = fx_ty(&fx, pair, fx_prim(&fx, P_I32), fx_prim(&fx, P_I32));
    CHECK(ty_match(fx.tf.tc, pat, ty, sat, &out));
    CHECK(subst_get(&out, sat, 0) != NULL);
    CHECK(subst_get(&out, sat, 0)->ty == fx_prim(&fx, P_I32));

    /* The repeat must be the same type. */
    subst_init(&out, fx.ar);
    ty = fx_ty(&fx, pair, fx_prim(&fx, P_I32), fx_prim(&fx, P_U8));
    CHECK(!ty_match(fx.tf.tc, pat, ty, sat, &out));

    fx_free(&fx);
}

static void rigid_parameters(void) {
    Fx fx;
    FxUnit *u;
    Decl other, vec, sat;
    const Type *w, *pat;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    other = fx_decl(&fx, "g", u, DC_FN, 1);
    sat = fx_sat_decl(&fx, u, 0);
    w = fx_param(&fx, other, 0);

    /* A pattern parameter of another owner is not a variable: it matches itself
       and nothing else. */
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, w, w, sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, w, fx_prim(&fx, P_I32), sat, &out));

    /* And it is not bound by a pattern of its own owner. */
    pat = fx_ty(&fx, vec, w);
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, pat, fx_ty(&fx, vec, w), sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, pat, fx_ty(&fx, vec, fx_prim(&fx, P_I32)), sat, &out));

    fx_free(&fx);
}

/* The wrappers of H.3 are part of the pattern: `ref(a, T)` matches only a
   shared view, and lifetimes are ignored. */
static void wrappers(void) {
    Fx fx;
    FxUnit *u;
    Decl sat, vec;
    const Type *t;
    const Region *ra, *rb;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    sat = fx_sat_decl(&fx, u, 1);
    t = fx_param(&fx, sat, 0);
    ra = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    rb = region_named(fx.tf.tc, intern(fx.tf.names, "b", 1), 1);

    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, fx_ref(&fx, t), fx_ref(&fx, fx_prim(&fx, P_I32)), sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, fx_ref(&fx, t), fx_mut(&fx, fx_prim(&fx, P_I32)), sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, fx_ref(&fx, t), fx_prim(&fx, P_I32), sat, &out));

    /* `mut(a, Vec(T))` against `mut(b, Vec(i32))`: the region is ignored, the
       constructor and the argument are not. */
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, fx_mut(&fx, fx_ty(&fx, vec, t)),
                   fx_mut_r(&fx, rb, fx_ty(&fx, vec, fx_prim(&fx, P_I32))), sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, fx_mut(&fx, fx_ty(&fx, vec, t)),
                    fx_ref_r(&fx, ra, fx_ty(&fx, vec, fx_prim(&fx, P_I32))), sat, &out));

    /* `own`, `[]T` and `slice_mut` are distinct constructors too. */
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, fx_own(&fx, t), fx_own(&fx, fx_prim(&fx, P_I32)), sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, fx_slice(&fx, t, false), fx_slice(&fx, fx_prim(&fx, P_I32), true),
                    sat, &out));
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, fx_slice(&fx, t, true), fx_slice(&fx, fx_prim(&fx, P_I32), true),
                   sat, &out));

    fx_free(&fx);
}

static void arrays(void) {
    Fx fx;
    FxUnit *u;
    Decl sat;
    const Type *t;
    const ConstTerm *n, *four;
    const Type *pat;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    sat = fx_sat_decl(&fx, u, 2);
    t = fx_param(&fx, sat, 0);
    n = cterm_param(fx.tf.tc, sat, 1);
    four = cterm_val(fx.tf.tc, 4);
    pat = ty_array(fx.tf.tc, t, n);

    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, pat, fx_array(&fx, fx_prim(&fx, P_U8), 4), sat, &out));
    CHECK(subst_get(&out, sat, 0) != NULL);
    CHECK(subst_get(&out, sat, 1) != NULL);
    CHECK(subst_get(&out, sat, 1)->term == four);

    /* A written `[4]T` pattern matches only 4 elements. */
    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, ty_array(fx.tf.tc, t, four), fx_array(&fx, fx_prim(&fx, P_U8), 4),
                   sat, &out));
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, ty_array(fx.tf.tc, t, four), fx_array(&fx, fx_prim(&fx, P_U8), 8),
                    sat, &out));

    /* A neutral pattern term matches only itself (overlap is coherence's rule,
       which does treat two neutrals as unifying). */
    subst_init(&out, fx.ar);
    CHECK(!ty_match(fx.tf.tc, ty_array(fx.tf.tc, t, cterm_neutral(fx.tf.tc, 1)),
                    fx_array(&fx, fx_prim(&fx, P_U8), 4), sat, &out));

    fx_free(&fx);
}

/* An unsolved inference variable on the right matches anything and binds
   nothing: dispatch answers RES_STUCK, but improvement needs the candidate. */
static void inference_variable(void) {
    Fx fx;
    FxUnit *u;
    Decl sat;
    const Type *t, *v;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    sat = fx_sat_decl(&fx, u, 1);
    t = fx_param(&fx, sat, 0);
    v = ty_var(fx.tf.tc, VK_GENERAL, fx.tf.at, false);

    subst_init(&out, fx.ar);
    CHECK(ty_match(fx.tf.tc, t, v, sat, &out));
    CHECK(subst_get(&out, sat, 0) == NULL);

    fx_free(&fx);
}

int main(void) {
    binds_once();
    rigid_parameters();
    wrappers();
    arrays();
    inference_variable();
    TEST_MAIN_END();
}
