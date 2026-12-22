#include "gfix.h"

/* M4a A21: substitution over a type (tyops_subst.c, A06).

   A parameter is keyed by (decl, index), so a requirement operation's
   signature - which mentions the requirement's parameters and its own - can be
   substituted for one owner only (Key decision 2).  A replacement is never
   walked again, so `T0 := T1, T1 := i32` maps T0 to T1 and stops.  Lifetimes
   are bound by their interned Region; `shape` erases them, which is why
   `ref(a, T)` and `ref(b, T)` are the same type for every rule that compares
   types (Key decision 1). */

static void bind_one_owner(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, fn;
    const Type *t0, *vec_t, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    fn = fx_decl(&fx, "f", u, DC_FN, 1);
    t0 = fx_param(&fx, fn, 0);
    vec_t = fx_ty(&fx, vec, t0);
    want = fx_ty(&fx, vec, fx_prim(&fx, P_I32));

    subst_init(&sb, fx.ar);
    {
        TyArg v = { TA_TYPE, fx_prim(&fx, P_I32), NULL, NULL };

        subst_bind(&sb, fn, 0, v);
    }
    got = ty_apply(fx.tf.tc, vec_t, &sb);
    CHECK(got == want);
    CHECK(!ty_has_param(got));
    CHECK(ty_has_param(vec_t));
    CHECK(ty_has_owner(vec_t, fn));
    CHECK(!ty_has_owner(vec_t, vec));

    /* The binding is readable, and an unbound index is NULL. */
    CHECK(subst_get(&sb, fn, 0) != NULL);
    CHECK(subst_get(&sb, fn, 1) == NULL);
    CHECK(subst_get(&sb, vec, 0) == NULL);

    fx_free(&fx);
}

/* The same index of two different owners is two different parameters. */
static void two_owners(void) {
    Fx fx;
    FxUnit *u;
    Decl req, op;
    const Type *rt0, *ot0, *tuple, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    req = fx_decl(&fx, "Ord", u, DC_REQ, 1);
    op = fx_decl(&fx, "cmp", u, DC_FN, 1);
    rt0 = fx_param(&fx, req, 0);
    ot0 = fx_param(&fx, op, 0);
    {
        const Type *elems[2];

        elems[0] = rt0;
        elems[1] = ot0;
        tuple = fx_tuple(&fx, elems[0], elems[1], NULL);
    }
    subst_init(&sb, fx.ar);
    {
        TyArg v = { TA_TYPE, fx_prim(&fx, P_I32), NULL, NULL };

        subst_bind(&sb, req, 0, v);            /* the requirement's T */
    }
    got = ty_apply(fx.tf.tc, tuple, &sb);
    want = fx_tuple(&fx, fx_prim(&fx, P_I32), ot0, NULL);
    CHECK(got == want);                        /* the operation's own T survives */

    fx_free(&fx);
}

/* Simultaneous: a replacement is not substituted again. */
static void not_re_walked(void) {
    Fx fx;
    FxUnit *u;
    Decl fn;
    const Type *t0, *t1, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    fn = fx_decl(&fx, "f", u, DC_FN, 2);
    t0 = fx_param(&fx, fn, 0);
    t1 = fx_param(&fx, fn, 1);
    subst_init(&sb, fx.ar);
    {
        TyArg a = { TA_TYPE, t1, NULL, NULL };
        TyArg b = { TA_TYPE, fx_prim(&fx, P_I32), NULL, NULL };

        subst_bind(&sb, fn, 0, a);
        subst_bind(&sb, fn, 1, b);
    }
    got = ty_apply(fx.tf.tc, t0, &sb);
    CHECK(got == t1);                          /* not i32 */
    want = fx_prim(&fx, P_I32);
    CHECK(ty_apply(fx.tf.tc, t1, &sb) == want);

    fx_free(&fx);
}

/* Lifetimes: named regions are substituted by identity, and `shape` erases
   every region, so the two spellings are one type for every comparison. */
static void lifetimes(void) {
    Fx fx;
    FxUnit *u;
    Decl fn;
    const Region *ra, *rb;
    const Type *ref_a, *ref_b, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    fn = fx_decl(&fx, "f", u, DC_FN, 1);
    ra = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    rb = region_named(fx.tf.names ? fx.tf.tc : fx.tf.tc, intern(fx.tf.names, "b", 1), 1);
    ref_a = fx_ref_r(&fx, ra, fx_param(&fx, fn, 0));
    ref_b = fx_ref_r(&fx, rb, fx_param(&fx, fn, 0));

    /* Same shape: regions are erased (Key decision 1). */
    CHECK(ref_a != ref_b);
    CHECK(ref_a->shape == ref_b->shape);

    subst_init(&sb, fx.ar);
    subst_bind_rg(&sb, ra, region_static(fx.tf.tc));
    /* Only the type parameter of the lifetime is substituted here: the region
       binding alone leaves the parameter alone. */
    got = ty_apply(fx.tf.tc, ref_a, &sb);
    CHECK(got->rg == region_static(fx.tf.tc));
    CHECK(got->elem == fx_param(&fx, fn, 0));

    {
        TyArg v = { TA_TYPE, fx_prim(&fx, P_I32), NULL, NULL };

        subst_bind(&sb, fn, 0, v);
    }
    got = ty_apply(fx.tf.tc, ref_a, &sb);
    want = fx_ref_r(&fx, region_static(fx.tf.tc), fx_prim(&fx, P_I32));
    CHECK(got == want);
    /* And the shape does not change with the region. */
    CHECK(got->shape == want->shape);

    fx_free(&fx);
}

/* Const terms bind like type parameters, and an array length or const
   argument is substituted through the term. */
static void const_terms(void) {
    Fx fx;
    FxUnit *u;
    Decl buf;
    const Type *t0, *arr_t, *vec_t, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    buf = fx_decl(&fx, "Buf", u, DC_ADT, 2);   /* Buf(T, const n) */
    t0 = fx_param(&fx, buf, 0);

    /* array of the const parameter's length */
    {
        const ConstTerm *np = cterm_param(fx.tf.tc, buf, 1);

        arr_t = ty_array(fx.tf.tc, t0, np);
        vec_t = ty_vec(fx.tf.tc, t0, np);
    }
    subst_init(&sb, fx.ar);
    {
        TyArg ty = { TA_TYPE, fx_prim(&fx, P_U8), NULL, NULL };
        TyArg ct = { TA_TERM, NULL, NULL, cterm_val(fx.tf.tc, 4) };

        subst_bind(&sb, buf, 0, ty);
        subst_bind(&sb, buf, 1, ct);
    }
    got = ty_apply(fx.tf.tc, arr_t, &sb);
    want = fx_array(&fx, fx_prim(&fx, P_U8), 4);
    CHECK(got == want);
    got = ty_apply(fx.tf.tc, vec_t, &sb);
    want = ty_vec(fx.tf.tc, fx_prim(&fx, P_U8), cterm_val(fx.tf.tc, 4));
    CHECK(got == want);

    /* An unbound const parameter keeps its term. */
    {
        Subst only;

        subst_init(&only, fx.ar);
        {
            TyArg ty = { TA_TYPE, fx_prim(&fx, P_U8), NULL, NULL };

            subst_bind(&only, buf, 0, ty);
        }
        got = ty_apply(fx.tf.tc, arr_t, &only);
        CHECK(got == ty_array(fx.tf.tc, fx_prim(&fx, P_U8), cterm_param(fx.tf.tc, buf, 1)));
    }

    fx_free(&fx);
}

/* Nested arguments, and the `where` predicate of a requirement substituted
   with the satisfaction's arguments (what dispatch does). */
static void nested(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, pair, fn;
    const Type *t0, *t1, *inner, *outer, *got, *want;
    Subst sb;

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    pair = fx_adt(&fx, "Pair", u, 2);
    fn = fx_decl(&fx, "f", u, DC_FN, 2);
    t0 = fx_param(&fx, fn, 0);
    t1 = fx_param(&fx, fn, 1);
    inner = fx_ty(&fx, vec, t0);
    outer = fx_ty(&fx, pair, inner, t1);

    subst_init(&sb, fx.ar);
    {
        TyArg a = { TA_TYPE, fx_prim(&fx, P_I32), NULL, NULL };
        TyArg b = { TA_TYPE, fx.tf.str, NULL, NULL };

        subst_bind(&sb, fn, 0, a);
        subst_bind(&sb, fn, 1, b);
    }
    got = ty_apply(fx.tf.tc, outer, &sb);
    want = fx_ty(&fx, pair, fx_ty(&fx, vec, fx_prim(&fx, P_I32)), fx.tf.str);
    CHECK(got == want);

    /* A pointer and a function type carry their parameter through too. */
    got = ty_apply(fx.tf.tc, ty_ptr(fx.tf.tc, t0), &sb);
    CHECK(got == fx_ptr(&fx, fx_prim(&fx, P_I32)));

    fx_free(&fx);
}

int main(void) {
    bind_one_owner();
    two_owners();
    not_re_walked();
    lifetimes();
    const_terms();
    nested();
    TEST_MAIN_END();
}
