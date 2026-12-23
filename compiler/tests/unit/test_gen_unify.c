#include "gfix.h"

/* M4a A22: unification of two argument tuples (tyops_unify.c, A07).

   The variables are the parameters of the two owners passed in; every other
   parameter is rigid.  Lifetimes are never compared (Key decision 1, rules.md
   H.2), const terms bind like type parameters, and two different neutral terms
   are assumed to unify so that a possible overlap is reported rather than
   assumed away (rules.md G.5.2). */

static void concrete_against_parameter(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, sa, sb;
    const Type *t, *vi32, *v_t;
    const Type *a1[1], *b1[1];
    Unifier *uf;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    sa = fx_sat_decl(&fx, u, 0);
    sb = fx_sat_decl(&fx, u, 0);
    t = fx_param(&fx, sa, 0);
    vi32 = fx_ty(&fx, vec, fx_prim(&fx, P_I32));
    v_t = fx_ty(&fx, vec, t);

    uf = unif_new(fx.ar);
    a1[0] = v_t;
    b1[0] = vi32;
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    subst_init(&out, fx.ar);
    CHECK(unif_bindings(uf, fx.tf.tc, sa, &out));
    CHECK(subst_get(&out, sa, 0) != NULL);
    CHECK(subst_get(&out, sa, 0)->ty == fx_prim(&fx, P_I32));
    CHECK(unif_apply(uf, fx.tf.tc, v_t) == vi32);

    /* A comparable pair that binds nothing. */
    uf = unif_new(fx.ar);
    a1[0] = vi32;
    b1[0] = vi32;
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    CHECK(unif_empty(uf));

    /* A different constructor is not an overlap. */
    uf = unif_new(fx.ar);
    a1[0] = v_t;
    b1[0] = fx_prim(&fx, P_I32);
    CHECK(!unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));

    fx_free(&fx);
}

/* `implement(T) R(T)` overlaps everything; `(T, T)` against `(i32, u8)` does
   not, because the repeat must agree. */
static void repeat_parameter(void) {
    Fx fx;
    FxUnit *u;
    Decl sa, sb;
    const Type *t, *i32, *u8;
    const Type *a2[2], *b2[2];
    Unifier *uf;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    sa = fx_sat_decl(&fx, u, 1);
    sb = fx_sat_decl(&fx, u, 0);
    t = fx_param(&fx, sa, 0);
    i32 = fx_prim(&fx, P_I32);
    u8 = fx_prim(&fx, P_U8);

    uf = unif_new(fx.ar);
    a2[0] = t;
    a2[1] = t;
    b2[0] = i32;
    b2[1] = i32;
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a2, b2, 2));

    uf = unif_new(fx.ar);
    b2[0] = i32;
    b2[1] = u8;
    CHECK(!unif_args(uf, fx.tf.tc, sa, sb, a2, b2, 2));

    fx_free(&fx);
}

/* Parameters of the two owners are renamed apart; a parameter of a third owner
   is rigid and equals only itself. */
static void renaming_apart(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, sa, sb, third;
    const Type *ta, *tb, *w;
    const Type *a1[1], *b1[1];
    Unifier *uf;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    sa = fx_sat_decl(&fx, u, 1);
    sb = fx_sat_decl(&fx, u, 1);
    third = fx_decl(&fx, "g", u, DC_FN, 1);
    ta = fx_param(&fx, sa, 0);
    tb = fx_param(&fx, sb, 0);
    w = fx_param(&fx, third, 0);

    uf = unif_new(fx.ar);
    a1[0] = fx_ty(&fx, vec, ta);
    b1[0] = fx_ty(&fx, vec, tb);
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    subst_init(&out, fx.ar);
    CHECK(unif_bindings(uf, fx.tf.tc, sa, &out));
    CHECK(subst_get(&out, sa, 0) != NULL);
    CHECK(subst_get(&out, sa, 0)->ty == tb);      /* the other owner's variable */

    /* A variable may be bound to a rigid parameter (that is unification, not
       matching); a rigid parameter itself is still not a variable, so it never
       becomes i32. */
    uf = unif_new(fx.ar);
    b1[0] = fx_ty(&fx, vec, w);
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    uf = unif_new(fx.ar);
    a1[0] = fx_ty(&fx, vec, w);
    b1[0] = fx_ty(&fx, vec, fx_prim(&fx, P_I32));
    CHECK(!unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));

    fx_free(&fx);
}

static void occurs_check(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, sa, sb;
    const Type *t;
    const Type *a1[1], *b1[1];
    Unifier *uf;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    sa = fx_sat_decl(&fx, u, 1);
    sb = fx_sat_decl(&fx, u, 0);
    t = fx_param(&fx, sa, 0);

    uf = unif_new(fx.ar);
    a1[0] = t;
    b1[0] = fx_ty(&fx, vec, t);
    CHECK(!unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));

    fx_free(&fx);
}

static void const_terms(void) {
    Fx fx;
    FxUnit *u;
    Decl sa, sb;
    const ConstTerm *n, *four, *eight, *neut1, *neut2;
    const Type *i32, *arr_n, *arr4, *arr8, *arr_other;
    const Type *a1[1], *b1[1];
    Unifier *uf;
    Subst out;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    sa = fx_sat_decl(&fx, u, 1);
    sb = fx_sat_decl(&fx, u, 0);
    i32 = fx_prim(&fx, P_I32);
    n = cterm_param(fx.tf.tc, sa, 0);
    four = cterm_val(fx.tf.tc, 4);
    eight = cterm_val(fx.tf.tc, 8);
    neut1 = cterm_neutral(fx.tf.tc, 0x11);
    neut2 = cterm_neutral(fx.tf.tc, 0x22);
    arr_n = ty_array(fx.tf.tc, i32, n);
    arr4 = ty_array(fx.tf.tc, i32, four);
    arr8 = ty_array(fx.tf.tc, i32, eight);
    arr_other = ty_array(fx.tf.tc, i32, neut1);

    /* `[n]T` against `[4]i32` binds the const parameter. */
    uf = unif_new(fx.ar);
    a1[0] = arr_n;
    b1[0] = arr4;
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    subst_init(&out, fx.ar);
    CHECK(unif_bindings(uf, fx.tf.tc, sa, &out));
    CHECK(subst_get(&out, sa, 0) != NULL);
    CHECK(subst_get(&out, sa, 0)->term == four);

    /* Two values that differ do not unify.  (`[n]i32` against `[8]i32` would
       unify - a parameter always does - so the pair here is value against
       value.) */
    uf = unif_new(fx.ar);
    a1[0] = arr4;
    b1[0] = arr8;
    CHECK(!unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));

    /* Two different neutral terms are treated as unifying, and the unifier says
       so (rules.md G.5.2). */
    uf = unif_new(fx.ar);
    a1[0] = arr_other;
    b1[0] = ty_array(fx.tf.tc, i32, neut2);
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    CHECK(unif_neutral_seen(uf));

    /* The same value twice is not a neutral assumption. */
    uf = unif_new(fx.ar);
    a1[0] = arr4;
    b1[0] = arr4;
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    CHECK(!unif_neutral_seen(uf));

    fx_free(&fx);
}

/* H.2 ignores lifetimes, so two views that differ only in their region are one
   type. */
static void lifetimes_ignored(void) {
    Fx fx;
    FxUnit *u;
    Decl sa, sb;
    const Region *ra, *rb;
    const Type *i32;
    const Type *a1[1], *b1[1];
    Unifier *uf;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    sa = fx_sat_decl(&fx, u, 0);
    sb = fx_sat_decl(&fx, u, 0);
    ra = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    rb = region_named(fx.tf.tc, intern(fx.tf.names, "b", 1), 1);
    i32 = fx_prim(&fx, P_I32);

    uf = unif_new(fx.ar);
    a1[0] = fx_ref_r(&fx, ra, i32);
    b1[0] = fx_ref_r(&fx, rb, i32);
    CHECK(a1[0] != b1[0]);
    CHECK(unif_args(uf, fx.tf.tc, sa, sb, a1, b1, 1));
    CHECK(unif_empty(uf));                         /* nothing was bound */

    fx_free(&fx);
}

int main(void) {
    concrete_against_parameter();
    repeat_parameter();
    renaming_apart();
    occurs_check();
    const_terms();
    lifetimes_ignored();
    TEST_MAIN_END();
}
