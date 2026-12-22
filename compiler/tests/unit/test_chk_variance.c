/* M5c c40 unit checks: declaration variance and variance composition
 * (spec/borrow-checker.md §10.6, spec/generics.md §2). */

#include "gfix.h"
#include "check/slots.h"

static const Region *vreg(Fx *f, uint32_t idx) {
    static const char *const nm[] = { "a", "b", "c", "d" };

    return region_named(f->tf.tc, intern(f->tf.names, nm[idx & 3u], 1), idx);
}

static TyFixDecl *td_of(Fx *f, Decl d) {
    return tyfix_find(&f->tf, d);
}

static void get_var(Fx *f, Decl d, uint32_t nlife, uint32_t ntype,
                    SirVariance *life, SirVariance *type) {
    variance_of_decl(f->tf.tc, d, nlife, ntype, life, type);
}

static void compose_and_join(void) {
    /* composition is the usual variance multiplication. */
    CHECK_EQ_INT(variance_compose(SV_CO, SV_CO), SV_CO);
    CHECK_EQ_INT(variance_compose(SV_CO, SV_CONTRA), SV_CONTRA);
    CHECK_EQ_INT(variance_compose(SV_CO, SV_INV), SV_INV);
    CHECK_EQ_INT(variance_compose(SV_CO, SV_BIV), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_CONTRA, SV_CO), SV_CONTRA);
    CHECK_EQ_INT(variance_compose(SV_CONTRA, SV_CONTRA), SV_CO);
    CHECK_EQ_INT(variance_compose(SV_CONTRA, SV_INV), SV_INV);
    CHECK_EQ_INT(variance_compose(SV_CONTRA, SV_BIV), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_INV, SV_CO), SV_INV);
    CHECK_EQ_INT(variance_compose(SV_INV, SV_CONTRA), SV_INV);
    CHECK_EQ_INT(variance_compose(SV_INV, SV_INV), SV_INV);
    CHECK_EQ_INT(variance_compose(SV_INV, SV_BIV), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_BIV, SV_CO), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_BIV, SV_CONTRA), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_BIV, SV_INV), SV_BIV);
    CHECK_EQ_INT(variance_compose(SV_BIV, SV_BIV), SV_BIV);

    /* join: BIV is bottom, CO/CONTRA join to INV. */
    CHECK_EQ_INT(variance_join(SV_BIV, SV_CO), SV_CO);
    CHECK_EQ_INT(variance_join(SV_BIV, SV_BIV), SV_BIV);
    CHECK_EQ_INT(variance_join(SV_CO, SV_CONTRA), SV_INV);
    CHECK_EQ_INT(variance_join(SV_CONTRA, SV_CO), SV_INV);
    CHECK_EQ_INT(variance_join(SV_CO, SV_INV), SV_INV);
    CHECK_EQ_INT(variance_join(SV_INV, SV_BIV), SV_INV);
    CHECK_EQ_INT(variance_join(SV_CONTRA, SV_CONTRA), SV_CONTRA);
}

/* ref, slice, str, own, gc, arrays and tuples are covariant; the lifetime of
 * every borrow is covariant in its own constructor too. */
static void covariant_rows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl d;
    TyFixDecl *td;
    const Type *T, *ra, *elems[2];
    SirVariance life[1], type[1];
    const Type *app_args[1];
    const Region *app_rgs[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    d = fx_adt(&f, "Cov", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    ra = ty_ref(tc, vreg(&f, 0), T);
    elems[0] = T;
    elems[1] = ra;
    tyfix_field(&f.tf, td, "r", ra);
    tyfix_field(&f.tf, td, "s", ty_slice(tc, vreg(&f, 0), T, false));
    tyfix_field(&f.tf, td, "t", ty_str(tc, vreg(&f, 0)));
    tyfix_field(&f.tf, td, "o", ty_own(tc, T));
    tyfix_field(&f.tf, td, "g", ty_gc(tc, T));
    tyfix_field(&f.tf, td, "a", ty_array(tc, T, cterm_val(tc, 4)));
    tyfix_field(&f.tf, td, "p", ty_tuple(tc, elems, 2));

    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_CO);

    /* variance_of_adt reads the counts from the application and reports the
       same declaration variance. */
    app_args[0] = ty_ref(tc, vreg(&f, 1), fx_prim(&f, P_I32));
    app_rgs[0] = vreg(&f, 0);
    life[0] = SV_BIV;
    type[0] = SV_BIV;
    variance_of_adt(tc, ty_adt(tc, d, app_args, 1, app_rgs, 1, NULL, 0),
                    life, 1, type, 1);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_CO);

    fx_free(&f);
}

/* mut and slice_mut are covariant in their lifetime and invariant in the
 * pointee; ptr is invariant in its pointee. */
static void mut_and_ptr_rows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl dm, dp;
    TyFixDecl *td;
    const Type *T;
    SirVariance life[2], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    dm = fx_adt(&f, "M", u, 1);
    td = td_of(&f, dm);
    T = ty_param(tc, dm, 0);
    tyfix_field(&f.tf, td, "m", ty_mut(tc, vreg(&f, 0), T));
    tyfix_field(&f.tf, td, "s", ty_slice(tc, vreg(&f, 1), T, true));
    life[0] = life[1] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, dm, 2, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(life[1], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);

    dp = fx_adt(&f, "P", u, 1);
    td = td_of(&f, dp);
    T = ty_param(tc, dp, 0);
    tyfix_field(&f.tf, td, "p", ty_ptr(tc, ty_ref(tc, vreg(&f, 0), T)));
    life[0] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, dp, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_INV);
    CHECK_EQ_INT(type[0], SV_INV);

    fx_free(&f);
}

/* Function types are contravariant in parameters and covariant in the
 * result; composition with a nested constructor follows the lattice. */
static void fn_and_contra_rows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl df, dc, dn;
    TyFixDecl *td;
    const Type *T, *params[1];
    SirVariance life[2], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    df = fx_adt(&f, "FnV", u, 1);
    td = td_of(&f, df);
    T = ty_param(tc, df, 0);
    params[0] = ty_ref(tc, vreg(&f, 0), T);
    tyfix_field(&f.tf, td, "f",
                ty_fn(tc, params, 1, ty_ref(tc, vreg(&f, 1), T), 0));
    life[0] = life[1] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, df, 2, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CONTRA);
    CHECK_EQ_INT(life[1], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);          /* contra + co */

    dc = fx_adt(&f, "Contra", u, 1);
    td = td_of(&f, dc);
    T = ty_param(tc, dc, 0);
    params[0] = ty_ref(tc, vreg(&f, 0), T);
    tyfix_field(&f.tf, td, "f",
                ty_fn(tc, params, 1, fx_prim(&f, P_I32), 0));
    life[0] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, dc, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CONTRA);
    CHECK_EQ_INT(type[0], SV_CONTRA);

    /* fn(mut(a, ref(b, i32))): a stays contravariant, b is invariant because
       mut makes its pointee invariant. */
    dn = fx_adt(&f, "FnNested", u, 0);
    td = td_of(&f, dn);
    params[0] = ty_mut(tc, vreg(&f, 0),
                       ty_ref(tc, vreg(&f, 1), fx_prim(&f, P_I32)));
    tyfix_field(&f.tf, td, "f", ty_fn(tc, params, 1, fx_prim(&f, P_I32), 0));
    life[0] = life[1] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, dn, 2, 0, life, NULL);
    CHECK_EQ_INT(life[0], SV_CONTRA);
    CHECK_EQ_INT(life[1], SV_INV);

    fx_free(&f);
}


/* Enum payloads participate in declaration variance like struct fields. */
static void enum_payload_rows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl d;
    TyFixDecl *td;
    TyFixVariant *v;
    const Type *T;
    SirVariance life[1], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    /* enum Choice(a: lifetime, T) { One(ref(a, T)), Two(T), None } */
    d = fx_adt(&f, "Choice", u, 1);
    td = td_of(&f, d);
    td->flags = ADF_ENUM;
    T = ty_param(tc, d, 0);
    v = tyfix_variant(&f.tf, td, "One");
    tyfix_variant_field(&f.tf, v, ty_ref(tc, vreg(&f, 0), T));
    v = tyfix_variant(&f.tf, td, "Two");
    tyfix_variant_field(&f.tf, v, T);
    v = tyfix_variant(&f.tf, td, "None");
    life[0] = type[0] = SV_BIV;
    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_CO);

    /* enum Shape(T) { F(fn(T)) } makes T contravariant. */
    d = fx_adt(&f, "Shape", u, 1);
    td = td_of(&f, d);
    td->flags = ADF_ENUM;
    T = ty_param(tc, d, 0);
    v = tyfix_variant(&f.tf, td, "F");
    {
        const Type *param[1];

        param[0] = T;
        tyfix_variant_field(&f.tf, v,
                            ty_fn(tc, param, 1, fx_prim(&f, P_I32), 0));
    }
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CONTRA);

    fx_free(&f);
}

/* A parameter that never occurs is bivariant. */
static void bivariant_row(void) {
    Fx f;
    FxUnit *u;
    Decl d;
    TyFixDecl *td;
    SirVariance life[1], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    d = fx_adt(&f, "Biv", u, 1);
    td = td_of(&f, d);
    tyfix_field(&f.tf, td, "x", fx_prim(&f, P_I32));
    life[0] = SV_INV;
    type[0] = SV_INV;
    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_BIV);
    CHECK_EQ_INT(type[0], SV_BIV);
    fx_free(&f);
}

/* Held(a, T) is mut(a, T): covariant in a, invariant in T, under any outer
 * variance; a `mut(a, T)` field has the identical profile. */
static void held_as_mut(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl dh, dholder, dmut, dcontra;
    TyFixDecl *td;
    const Type *T, *params[1], *hargs[1];
    const Region *hrgs[1];
    SirVariance life[1], type[1], hlife[1], htype[1], ml[1], mt[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    dh = fx_adt(&f, "Held", u, 1);
    td = td_of(&f, dh);
    td->flags |= ADF_HELD;

    dholder = fx_adt(&f, "Holder", u, 1);
    td = td_of(&f, dholder);
    T = ty_param(tc, dholder, 0);
    hargs[0] = T;
    hrgs[0] = vreg(&f, 0);
    tyfix_field(&f.tf, td, "h",
                ty_adt(tc, dh, hargs, 1, hrgs, 1, NULL, 0));
    life[0] = type[0] = SV_BIV;
    get_var(&f, dholder, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);

    dmut = fx_adt(&f, "MutHolder", u, 1);
    td = td_of(&f, dmut);
    T = ty_param(tc, dmut, 0);
    tyfix_field(&f.tf, td, "m", ty_mut(tc, vreg(&f, 0), T));
    ml[0] = mt[0] = SV_BIV;
    get_var(&f, dmut, 1, 1, ml, mt);
    CHECK_EQ_INT(ml[0], life[0]);
    CHECK_EQ_INT(mt[0], type[0]);

    /* Held under a contravariant outer position: a is contravariant, T invariant. */
    dcontra = fx_adt(&f, "HeldContra", u, 1);
    td = td_of(&f, dcontra);
    T = ty_param(tc, dcontra, 0);
    hargs[0] = T;
    hrgs[0] = vreg(&f, 0);
    params[0] = ty_adt(tc, dh, hargs, 1, hrgs, 1, NULL, 0);
    tyfix_field(&f.tf, td, "f",
                ty_fn(tc, params, 1, fx_prim(&f, P_I32), 0));
    life[0] = type[0] = SV_BIV;
    get_var(&f, dcontra, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CONTRA);
    CHECK_EQ_INT(type[0], SV_INV);

    /* Held itself carries no data and no variance of its own. */
    hlife[0] = htype[0] = SV_CO;
    get_var(&f, dh, 1, 1, hlife, htype);
    CHECK_EQ_INT(hlife[0], SV_BIV);
    CHECK_EQ_INT(htype[0], SV_BIV);

    fx_free(&f);
}

/* dyn_own(R + a) is covariant in a; dyn_ref/dyn_mut too; erased payload
 * arguments are invariant. */
static void dyn_own_row(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl d;
    TyFixDecl *td;
    const Type *T, *payload[1];
    SirVariance life[1], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    d = fx_adt(&f, "DynOwn", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    payload[0] = T;
    tyfix_field(&f.tf, td, "d",
                ty_dyn(tc, DYN_OWN, NULL, payload, 1, vreg(&f, 0), 0));
    life[0] = type[0] = SV_BIV;
    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);

    /* dyn_own(R) without a lifetime bound mentions no parameter. */
    d = fx_adt(&f, "DynOwnBare", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    payload[0] = T;
    tyfix_field(&f.tf, td, "d",
                ty_dyn(tc, DYN_OWN, NULL, payload, 1, region_static(tc), 0));
    life[0] = type[0] = SV_BIV;
    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_BIV);
    CHECK_EQ_INT(type[0], SV_INV);

    d = fx_adt(&f, "DynRef", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    payload[0] = T;
    tyfix_field(&f.tf, td, "d",
                ty_dyn(tc, DYN_REF, NULL, payload, 1, vreg(&f, 0), 0));
    life[0] = type[0] = SV_BIV;
    get_var(&f, d, 1, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);

    d = fx_adt(&f, "DynMut", u, 0);
    td = td_of(&f, d);
    tyfix_field(&f.tf, td, "d",
                ty_dyn(tc, DYN_MUT, NULL, NULL, 0, vreg(&f, 0), 0));
    life[0] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, d, 1, 0, life, type);
    CHECK_EQ_INT(life[0], SV_CO);

    fx_free(&f);
}

/* Recursive declarations converge by the monotone fixed point. */
static void recursive_rows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl node, inv, biv, a, b;
    TyFixDecl *td;
    const Type *T, *args[1];
    SirVariance type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    node = fx_adt(&f, "Node", u, 1);
    td = td_of(&f, node);
    T = ty_param(tc, node, 0);
    args[0] = T;
    tyfix_field(&f.tf, td, "next",
                ty_own(tc, ty_adt(tc, node, args, 1, NULL, 0, NULL, 0)));
    tyfix_field(&f.tf, td, "v", T);
    type[0] = SV_BIV;
    get_var(&f, node, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CO);

    inv = fx_adt(&f, "RecInv", u, 1);
    td = td_of(&f, inv);
    T = ty_param(tc, inv, 0);
    args[0] = T;
    tyfix_field(&f.tf, td, "f", ty_fn(tc, args, 1, fx_prim(&f, P_I32), 0));
    tyfix_field(&f.tf, td, "next",
                ty_own(tc, ty_adt(tc, inv, args, 1, NULL, 0, NULL, 0)));
    type[0] = SV_BIV;
    get_var(&f, inv, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CONTRA);

    biv = fx_adt(&f, "RecBiv", u, 1);
    td = td_of(&f, biv);
    T = ty_param(tc, biv, 0);
    args[0] = T;
    tyfix_field(&f.tf, td, "next",
                ty_own(tc, ty_adt(tc, biv, args, 1, NULL, 0, NULL, 0)));
    type[0] = SV_CO;
    get_var(&f, biv, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_BIV);

    /* Mutual recursion: A(T) -> own(B(T)), B(T) -> own(A(T)), T. */
    a = fx_adt(&f, "MutA", u, 1);
    b = fx_adt(&f, "MutB", u, 1);
    td = td_of(&f, a);
    T = ty_param(tc, a, 0);
    args[0] = T;
    tyfix_field(&f.tf, td, "b",
                ty_own(tc, ty_adt(tc, b, args, 1, NULL, 0, NULL, 0)));
    td = td_of(&f, b);
    T = ty_param(tc, b, 0);
    args[0] = T;
    tyfix_field(&f.tf, td, "a",
                ty_own(tc, ty_adt(tc, a, args, 1, NULL, 0, NULL, 0)));
    tyfix_field(&f.tf, td, "v", T);
    type[0] = SV_BIV;
    get_var(&f, a, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CO);
    type[0] = SV_BIV;
    get_var(&f, b, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CO);

    fx_free(&f);
}

/* Interior-mutability heads (Mutex, Cell, ...) are invariant in their type
 * parameters whatever their fields say. */
static void interior_invariance(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl d;
    TyFixDecl *td;
    const Type *T;
    SirVariance type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;

    d = fx_adt(&f, "Mutex", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_INV);

    d = fx_adt(&f, "Cell", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "x", T);
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_INV);

    d = fx_adt(&f, "Atomic", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "x", T);
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_INV);

    /* A GC-carrying container head is interior-mutable too. */
    d = fx_adt(&f, "DynList", u, 1);
    td = td_of(&f, d);
    td->flags |= ADF_GC_CARRYING;
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_INV);

    /* Control: the same field on a plain struct stays covariant. */
    d = fx_adt(&f, "Boxed", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    type[0] = SV_BIV;
    get_var(&f, d, 0, 1, NULL, type);
    CHECK_EQ_INT(type[0], SV_CO);

    fx_free(&f);
}

/* Mixed lifetime and type parameters, and the capacities of variance_of_decl. */
static void mixed_parameters(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl d;
    TyFixDecl *td;
    const Type *T;
    SirVariance life[2], type[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    d = fx_adt(&f, "Mix", u, 1);
    td = td_of(&f, d);
    T = ty_param(tc, d, 0);
    tyfix_field(&f.tf, td, "a", ty_ref(tc, vreg(&f, 0), T));
    tyfix_field(&f.tf, td, "b", ty_mut(tc, vreg(&f, 1), T));
    life[0] = life[1] = SV_BIV;
    type[0] = SV_BIV;
    get_var(&f, d, 2, 1, life, type);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(life[1], SV_CO);
    CHECK_EQ_INT(type[0], SV_INV);

    /* Asking only for the lifetime variances leaves the type array alone. */
    life[0] = life[1] = SV_BIV;
    get_var(&f, d, 2, 0, life, NULL);
    CHECK_EQ_INT(life[0], SV_CO);
    CHECK_EQ_INT(life[1], SV_CO);

    fx_free(&f);
}

int main(void) {
    compose_and_join();
    covariant_rows();
    mut_and_ptr_rows();
    fn_and_contra_rows();
    enum_payload_rows();
    bivariant_row();
    held_as_mut();
    dyn_own_row();
    recursive_rows();
    interior_invariance();
    mixed_parameters();
    TEST_MAIN_END();
}
