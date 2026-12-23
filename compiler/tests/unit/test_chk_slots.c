/* M5c c41 unit checks: canonical region slots (spec/borrow-checker.md
 * §10.6), the Drop-Check Rule slot mask (§10.4, Q192/Q207, SI-067) and the
 * wired TyView callbacks. */

#include "gfix.h"
#include "check/check.h"
#include "check/slots.h"
#include "sir/tyview.h"

static const Region *vreg(Fx *f, uint32_t idx) {
    static const char *const nm[] = { "a", "b", "c", "d" };

    return region_named(f->tf.tc, intern(f->tf.names, nm[idx & 3u], 1), idx);
}

static TyFixDecl *td_of(Fx *f, Decl d) {
    return tyfix_find(&f->tf, d);
}

static SirSlot mk_slot(uint8_t kind, uint8_t var, uint32_t id) {
    SirSlot s;

    s.kind = kind;
    s.var = var;
    s.id = id;
    return s;
}

static void ck_count(TyCtx *tc, const Type *t, uint32_t want) {
    CHECK_EQ_INT(ty_slots(tc, t, NULL, 0), want);
}

/* Check that T has N canonical slots with the given (kind, variance, id)
 * triples (up to 8). */
static void ck_slots(TyCtx *tc, const Type *t,
                     const SirSlot *want, uint32_t n) {
    SirSlot got[8];
    uint32_t total = ty_slots(tc, t, got, 8);
    uint32_t i;

    CHECK_EQ_INT(total, n);
    for (i = 0; i < n && i < 8; i++) {
        CHECK_EQ_INT(got[i].kind, want[i].kind);
        CHECK_EQ_INT(got[i].var, want[i].var);
        CHECK_EQ_INT(got[i].id, want[i].id);
    }
}

/* Check the Drop-Check Rule mask of T and that it aligns with ty_slots. */
static void ck_drop(Fx *f, const Type *t, const uint8_t *want, uint32_t n) {
    uint8_t mask[8];
    uint32_t total, i;

    memset(mask, 0xAA, sizeof mask);
    total = drop_slots(f->tf.tc, f->g, NULL, t, mask, 8);
    CHECK_EQ_INT(total, ty_slots(f->tf.tc, t, NULL, 0));
    CHECK_EQ_INT(total, n);
    for (i = 0; i < n && i < 8; i++)
        CHECK_EQ_INT(mask[i], want[i]);
}

/* A Drop implementation over TARGET whose pattern has the given arguments and
 * lifetimes (the implementation declaration owns any TY_PARAMs in TARGS). */
static SatId add_drop_sat(Fx *f, ReqId rd, FxUnit *u, Decl sd, Decl target,
                          const Type *const *targs, uint32_t ntargs,
                          const Region *const *rgs, uint32_t nrgs,
                          uint32_t may_dangle) {
    const Type *pat = ty_adt(f->tf.tc, target, targs, ntargs, rgs, nrgs, NULL, 0);
    SatId sid = fx_sat_add(f, fx_sat_rec(f, sd, rd, u, &pat, 1, NULL, 0));

    if (may_dangle)
        fx_sat_mut(f, sid)->may_dangle = may_dangle;
    return sid;
}

/* ---- canonical slot order ---- */

static void slots_leaves_and_borrows(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl pd;
    const Type *T, *i32, *elems[3];
    const Region *ra, *rb, *rc;
    SirSlot want[8];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    rc = vreg(&f, 2);
    pd = fx_decl(&f, "TP", u, DC_ADT, 1);
    T = ty_param(tc, pd, 0);

    /* No region occurrences. */
    ck_count(tc, i32, 0);
    ck_count(tc, T, 0);
    ck_count(tc, ty_vec(tc, i32, cterm_val(tc, 4)), 0);
    ck_count(tc, ty_mask(tc, cterm_val(tc, 8)), 0);

    /* Every borrow constructor emits its region first. */
    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    ck_slots(tc, ty_str(tc, ra), want, 1);
    ck_slots(tc, ty_ref(tc, ra, i32), want, 1);
    ck_slots(tc, ty_mut(tc, ra, i32), want, 1);
    ck_slots(tc, ty_slice(tc, ra, i32, false), want, 1);
    ck_slots(tc, ty_slice(tc, ra, i32, true), want, 1);

    want[0] = mk_slot(SRK_STATIC, SV_CO, 0);
    ck_slots(tc, ty_ref(tc, region_static(tc), i32), want, 1);
    want[0] = mk_slot(SRK_ELIDED, SV_CO, 0);
    ck_slots(tc, ty_ref(tc, region_elided(tc), i32), want, 1);

    /* Nested constructors: order is outer region then element, and variance
       composes through mut/ref/ptr. */
    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    want[1] = mk_slot(SRK_PARAM, SV_INV, 1);
    ck_slots(tc, ty_mut(tc, ra, ty_ref(tc, rb, i32)), want, 2);

    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    want[1] = mk_slot(SRK_PARAM, SV_CO, 1);
    ck_slots(tc, ty_ref(tc, ra, ty_mut(tc, rb, i32)), want, 2);

    want[0] = mk_slot(SRK_PARAM, SV_INV, 0);
    ck_slots(tc, ty_ptr(tc, ty_ref(tc, ra, i32)), want, 1);

    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    ck_slots(tc, ty_own(tc, ty_ref(tc, ra, i32)), want, 1);
    ck_slots(tc, ty_gc(tc, ty_ref(tc, ra, i32)), want, 1);
    ck_slots(tc, ty_array(tc, ty_ref(tc, ra, i32), cterm_val(tc, 4)), want, 1);

    /* Tuples: elements in order, outer variance passes through. */
    elems[0] = ty_ref(tc, ra, i32);
    elems[1] = ty_mut(tc, rb, i32);
    elems[2] = ty_str(tc, rc);
    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    want[1] = mk_slot(SRK_PARAM, SV_CO, 1);
    want[2] = mk_slot(SRK_PARAM, SV_CO, 2);
    ck_slots(tc, ty_tuple(tc, elems, 3), want, 3);

    elems[0] = ty_mut(tc, ra, ty_ref(tc, rb, i32));
    elems[1] = ty_str(tc, rc);
    want[0] = mk_slot(SRK_PARAM, SV_CO, 0);
    want[1] = mk_slot(SRK_PARAM, SV_INV, 1);
    want[2] = mk_slot(SRK_PARAM, SV_CO, 2);
    ck_slots(tc, ty_tuple(tc, elems, 2), want, 3);

    fx_free(&f);
}

static void slots_fn_and_closures(void) {
    Fx f;
    TyCtx *tc;
    const Type *i32, *params[2], *fn1, *fn2, *fn3;
    const Region *ra, *rb, *rc;
    SirSlot want[8];

    fx_new(&f);
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    rc = vreg(&f, 2);

    /* fn(ref(a, i32)) -> ref(b, i32): contravariant parameter, covariant result. */
    params[0] = ty_ref(tc, ra, i32);
    fn1 = ty_fn(tc, params, 1, ty_ref(tc, rb, i32), 0);
    want[0] = mk_slot(SRK_PARAM, SV_CONTRA, 0);
    want[1] = mk_slot(SRK_PARAM, SV_CO, 1);
    ck_slots(tc, fn1, want, 2);

    /* fn(mut(a, ref(b, i32)), str(c)) -> ref(d, i32). */
    params[0] = ty_mut(tc, ra, ty_ref(tc, rb, i32));
    params[1] = ty_str(tc, rc);
    fn3 = ty_fn(tc, params, 2, ty_ref(tc, vreg(&f, 3), i32), 0);
    want[0] = mk_slot(SRK_PARAM, SV_CONTRA, 0);
    want[1] = mk_slot(SRK_PARAM, SV_INV, 1);
    want[2] = mk_slot(SRK_PARAM, SV_CONTRA, 2);
    want[3] = mk_slot(SRK_PARAM, SV_CO, 3);
    ck_slots(tc, fn3, want, 4);

    /* Closure types: the outer borrow follows the borrow rule, the pointee
       follows the function rule; mut makes the whole pointee invariant. */
    params[0] = ty_ref(tc, rb, i32);
    fn2 = ty_fn(tc, params, 1, ty_ref(tc, rc, i32), 0);
    ck_slots(tc, ty_ref(tc, ra, fn2), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_CONTRA, 1),
        mk_slot(SRK_PARAM, SV_CO, 2) }, 3);
    ck_slots(tc, ty_mut(tc, ra, fn2), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_INV, 1),
        mk_slot(SRK_PARAM, SV_INV, 2) }, 3);
    /* closure own/gc carry no borrow region of their own. */
    ck_slots(tc, ty_own(tc, fn2), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CONTRA, 1),
        mk_slot(SRK_PARAM, SV_CO, 2) }, 2);
    ck_slots(tc, ty_gc(tc, fn2), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CONTRA, 1),
        mk_slot(SRK_PARAM, SV_CO, 2) }, 2);

    fx_free(&f);
}

static void slots_adt_order(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl ds, dpair, dcontra, dbiv, dheld, dmutex, dcell, dopt;
    TyFixDecl *td;
    const Type *i32, *T, *params[1], *args[3], *hargs[1];
    const Region *rgs[3], *hrgs[1];

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);

    /* struct S(a: lifetime, T) { x: ref(a, T) } */
    ds = fx_adt(&f, "S", u, 1);
    td = td_of(&f, ds);
    T = ty_param(tc, ds, 0);
    tyfix_field(&f.tf, td, "x", ty_ref(tc, vreg(&f, 0), T));

    args[0] = ty_ref(tc, vreg(&f, 1), i32);
    rgs[0] = vreg(&f, 0);
    ck_slots(tc, ty_adt(tc, ds, args, 1, rgs, 1, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_CO, 1) }, 2);

    /* Lifetime arguments first, then type arguments, depth first:
       Pair(a, b, T) with S(c, ref(d, i32)) yields a, b, c, d. */
    dpair = fx_adt(&f, "Pair", u, 1);
    td = td_of(&f, dpair);
    T = ty_param(tc, dpair, 0);
    tyfix_field(&f.tf, td, "x", ty_ref(tc, vreg(&f, 0), T));
    tyfix_field(&f.tf, td, "y", ty_ref(tc, vreg(&f, 1), T));
    {
        const Type *s_arg = ty_ref(tc, vreg(&f, 3), i32);
        const Type *p_arg = ty_adt(tc, ds, &s_arg, 1, (const Region *[]){ vreg(&f, 2) }, 1, NULL, 0);

        args[0] = p_arg;
        rgs[0] = vreg(&f, 0);
        rgs[1] = vreg(&f, 1);
        ck_slots(tc, ty_adt(tc, dpair, args, 1, rgs, 2, NULL, 0), (const SirSlot[]){
            mk_slot(SRK_PARAM, SV_CO, 0),
            mk_slot(SRK_PARAM, SV_CO, 1),
            mk_slot(SRK_PARAM, SV_CO, 2),
            mk_slot(SRK_PARAM, SV_CO, 3) }, 4);
    }

    /* Contravariant and bivariant declarations propagate to the argument slots. */
    dcontra = fx_adt(&f, "Contra", u, 1);
    td = td_of(&f, dcontra);
    T = ty_param(tc, dcontra, 0);
    params[0] = ty_ref(tc, vreg(&f, 0), T);
    tyfix_field(&f.tf, td, "f", ty_fn(tc, params, 1, i32, 0));
    args[0] = ty_ref(tc, vreg(&f, 1), i32);
    rgs[0] = vreg(&f, 0);
    ck_slots(tc, ty_adt(tc, dcontra, args, 1, rgs, 1, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CONTRA, 0),
        mk_slot(SRK_PARAM, SV_CONTRA, 1) }, 2);

    dbiv = fx_adt(&f, "Biv", u, 1);
    td = td_of(&f, dbiv);
    tyfix_field(&f.tf, td, "x", i32);
    args[0] = ty_ref(tc, vreg(&f, 1), i32);
    ck_slots(tc, ty_adt(tc, dbiv, args, 1, rgs, 1, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_BIV, 0),
        mk_slot(SRK_PARAM, SV_BIV, 1) }, 2);

    /* Opaque lifetime-bearing declaration: its only slot is bivariant. */
    dopt = fx_adt(&f, "Opaque", u, 0);
    ck_slots(tc, ty_adt(tc, dopt, NULL, 0, rgs, 1, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_BIV, 0) }, 1);

    /* Held(a, T) is mut(a, T): one slot for a (covariant), T invariant. */
    dheld = fx_adt(&f, "Held", u, 1);
    td = td_of(&f, dheld);
    td->flags |= ADF_HELD;
    hargs[0] = ty_ref(tc, vreg(&f, 1), i32);
    hrgs[0] = vreg(&f, 0);
    ck_slots(tc, ty_adt(tc, dheld, hargs, 1, hrgs, 1, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_INV, 1) }, 2);

    /* Interior-mutability heads: type arguments invariant. */
    dmutex = fx_adt(&f, "Mutex", u, 1);
    td = td_of(&f, dmutex);
    T = ty_param(tc, dmutex, 0);
    tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    args[0] = ty_ref(tc, vreg(&f, 1), i32);
    ck_slots(tc, ty_adt(tc, dmutex, args, 1, NULL, 0, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_INV, 1) }, 1);

    dcell = fx_adt(&f, "Cell", u, 1);
    td = td_of(&f, dcell);
    T = ty_param(tc, dcell, 0);
    tyfix_field(&f.tf, td, "x", T);
    ck_slots(tc, ty_adt(tc, dcell, args, 1, NULL, 0, NULL, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_INV, 1) }, 1);

    fx_free(&f);
}

static void slots_dyn(void) {
    Fx f;
    TyCtx *tc;
    const Type *i32, *payload[1];
    const Region *ra, *rb;

    fx_new(&f);
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    payload[0] = ty_ref(tc, rb, i32);

    /* The lifetime bound comes first and is covariant for every dyn kind,
       including dyn_own(R + a); erased payload arguments are invariant. */
    ck_slots(tc, ty_dyn(tc, DYN_REF, NULL, payload, 1, ra, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_INV, 1) }, 2);
    ck_slots(tc, ty_dyn(tc, DYN_MUT, NULL, payload, 1, ra, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_INV, 1) }, 2);
    ck_slots(tc, ty_dyn(tc, DYN_OWN, NULL, payload, 1, ra, 0), (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0),
        mk_slot(SRK_PARAM, SV_INV, 1) }, 2);
    ck_slots(tc, ty_dyn(tc, DYN_OWN, NULL, NULL, 0, region_static(tc), 0), (const SirSlot[]){
        mk_slot(SRK_STATIC, SV_CO, 0) }, 1);
    ck_slots(tc, ty_dyn(tc, DYN_REF, NULL, NULL, 0, region_elided(tc), 0), (const SirSlot[]){
        mk_slot(SRK_ELIDED, SV_CO, 0) }, 1);

    fx_free(&f);
}

static void slots_capacity(void) {
    Fx f;
    TyCtx *tc;
    const Type *i32, *elems[3], *t;
    SirSlot got[3];
    uint32_t n;

    fx_new(&f);
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    elems[0] = ty_ref(tc, vreg(&f, 0), i32);
    elems[1] = ty_mut(tc, vreg(&f, 1), i32);
    elems[2] = ty_str(tc, vreg(&f, 2));
    t = ty_tuple(tc, elems, 3);

    CHECK_EQ_INT(ty_slots(tc, t, NULL, 0), 3);
    got[0] = got[1] = got[2] = mk_slot(0, 0, 0xFFFFu);
    n = ty_slots(tc, t, got, 2);
    CHECK_EQ_INT(n, 3);
    CHECK_EQ_INT(got[0].id, 0);
    CHECK_EQ_INT(got[1].id, 1);
    CHECK_EQ_INT(got[2].id, 0xFFFFu);
    got[0] = mk_slot(0, 0, 0xFFFFu);
    CHECK_EQ_INT(ty_slots(tc, t, got, 0), 3);
    CHECK_EQ_INT(got[0].id, 0xFFFFu);

    fx_free(&f);
}

/* ---- Drop-Check Rule slot mask ---- */

static void drop_vec_and_audit(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    ReqId rd;
    Decl vec, audit, leaf, sd;
    TyFixDecl *td;
    const Type *T, *i32, *arg, *leaf_ra, *t_ref, *t_leaf;
    const Region *ra;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rd = fx_prelude_req(&f, PR_DROP, 1);

    /* Vec(T) with Drop and may_dangle(T) over a field own(T). */
    vec = fx_adt(&f, "Vec", u, 1);
    td = td_of(&f, vec);
    td->flags |= ADF_HAS_DROP;
    T = ty_param(tc, vec, 0);
    tyfix_field(&f.tf, td, "buf", ty_own(tc, T));
    sd = fx_sat_decl(&f, u, 1);
    {
        const Type *sat_t = ty_param(tc, sd, 0);

        add_drop_sat(&f, rd, u, sd, vec, &sat_t, 1, NULL, 0, 1u << 0);
    }

    /* Vec(ref(a, T)): the element borrow is not drop-live. */
    arg = ty_ref(tc, ra, i32);
    t_ref = ty_adt(tc, vec, &arg, 1, NULL, 0, NULL, 0);
    ck_count(tc, t_ref, 1);
    ck_slots(tc, t_ref, (const SirSlot[]){
        mk_slot(SRK_PARAM, SV_CO, 0) }, 1);
    ck_drop(&f, t_ref, (const uint8_t[]){ 0 }, 1);

    /* A struct field holding a borrow uses no lifetime on drop. */
    leaf = fx_adt(&f, "Leaf", u, 0);
    td = td_of(&f, leaf);
    tyfix_field(&f.tf, td, "r", ty_ref(tc, vreg(&f, 0), i32));
    leaf_ra = ty_adt(tc, leaf, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    t_leaf = ty_adt(tc, vec, &leaf_ra, 1, NULL, 0, NULL, 0);
    ck_count(tc, t_leaf, 1);
    ck_drop(&f, t_leaf, (const uint8_t[]){ 0 }, 1);

    /* Audit(T) with Drop and no may_dangle: ref(a, T) is drop-live. */
    audit = fx_adt(&f, "Audit", u, 1);
    td = td_of(&f, audit);
    td->flags |= ADF_HAS_DROP;
    T = ty_param(tc, audit, 0);
    tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    sd = fx_sat_decl(&f, u, 1);
    {
        const Type *sat_t = ty_param(tc, sd, 0);

        add_drop_sat(&f, rd, u, sd, audit, &sat_t, 1, NULL, 0, 0);
    }
    t_ref = ty_adt(tc, audit, &arg, 1, NULL, 0, NULL, 0);
    ck_count(tc, t_ref, 1);
    ck_drop(&f, t_ref, (const uint8_t[]){ 1 }, 1);

    fx_free(&f);
}

static void drop_guard_and_fields(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    ReqId rd;
    Decl scratch, wrap, wrapper, sd;
    TyFixDecl *td;
    const Type *i32, *s_ra, *w_ra;
    const Region *ra, *rb;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    rd = fx_prelude_req(&f, PR_DROP, 1);

    /* Scratch(a): a guard whose Drop uses its lifetime parameter. */
    scratch = fx_adt(&f, "Scratch", u, 0);
    td = td_of(&f, scratch);
    td->flags |= ADF_HAS_DROP;
    sd = fx_sat_decl(&f, u, 1);
    add_drop_sat(&f, rd, u, sd, scratch, NULL, 0, (const Region *[]){ ra }, 1, 0);
    s_ra = ty_adt(tc, scratch, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, s_ra, 1);
    ck_drop(&f, s_ra, (const uint8_t[]){ 1 }, 1);

    /* A struct holding a guard uses a on drop (rule 1 recursion). */
    wrap = fx_adt(&f, "Wrap", u, 0);
    td = td_of(&f, wrap);
    tyfix_field(&f.tf, td, "g", ty_adt(tc, scratch, NULL, 0,
                                       (const Region *[]){ vreg(&f, 0) }, 1,
                                       NULL, 0));
    w_ra = ty_adt(tc, wrap, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, w_ra, 1);
    ck_drop(&f, w_ra, (const uint8_t[]){ 1 }, 1);

    /* A struct holding only a borrow does not keep it live on drop. */
    wrapper = fx_adt(&f, "Wrapper", u, 0);
    td = td_of(&f, wrapper);
    tyfix_field(&f.tf, td, "r", ty_ref(tc, vreg(&f, 0), i32));
    w_ra = ty_adt(tc, wrapper, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, w_ra, 1);
    ck_drop(&f, w_ra, (const uint8_t[]){ 0 }, 1);

    /* Tuple and array elements are walked in order. */
    {
        const Type *elems[2];
        const Type *t;

        elems[0] = ty_adt(tc, scratch, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
        elems[1] = ty_ref(tc, rb, i32);
        t = ty_tuple(tc, elems, 2);
        ck_count(tc, t, 2);
        ck_drop(&f, t, (const uint8_t[]){ 1, 0 }, 2);
        t = ty_array(tc, ty_adt(tc, scratch, NULL, 0,
                                (const Region *[]){ ra }, 1, NULL, 0),
                     cterm_val(tc, 4));
        ck_count(tc, t, 1);
        ck_drop(&f, t, (const uint8_t[]){ 1 }, 1);
    }

    fx_free(&f);
}

static void drop_leaf_borrows(void) {
    Fx f;
    TyCtx *tc;
    const Type *i32, *params[1], *elems[2], *t;
    const Region *ra, *rb;

    fx_new(&f);
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);

    ck_drop(&f, ty_ref(tc, ra, i32), (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_mut(tc, ra, i32), (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_slice(tc, ra, i32, false), (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_slice(tc, ra, i32, true), (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_str(tc, ra), (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_ptr(tc, ty_ref(tc, ra, i32)), (const uint8_t[]){ 0 }, 1);
    params[0] = ty_ref(tc, ra, i32);
    ck_drop(&f, ty_fn(tc, params, 1, i32, 0), (const uint8_t[]){ 0 }, 1);
    params[0] = NULL;
    elems[0] = ty_ref(tc, ra, i32);
    elems[1] = ty_mut(tc, rb, i32);
    t = ty_tuple(tc, elems, 2);
    ck_drop(&f, t, (const uint8_t[]){ 0, 0 }, 2);
    ck_drop(&f, ty_array(tc, ty_ref(tc, ra, i32), cterm_val(tc, 4)),
            (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_dyn(tc, DYN_REF, NULL, NULL, 0, ra, 0),
            (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_dyn(tc, DYN_MUT, NULL, NULL, 0, ra, 0),
            (const uint8_t[]){ 0 }, 1);
    ck_drop(&f, ty_dyn(tc, DYN_OWN, NULL, NULL, 0, ra, 0),
            (const uint8_t[]){ 1 }, 1);

    /* own(T) treats T as may_dangle: own(ref(a, i32)) uses no lifetime. */
    ck_drop(&f, ty_own(tc, ty_ref(tc, ra, i32)), (const uint8_t[]){ 0 }, 1);

    fx_free(&f);
}

static void drop_own_held_and_recursion(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    ReqId rd;
    Decl audit, held, rec, rec_plain, sd;
    TyFixDecl *td;
    const Type *i32, *arg, *hargs[1], *t;
    const Region *ra, *rb;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    rd = fx_prelude_req(&f, PR_DROP, 1);

    /* Audit(T) with a non-may_dangle Drop. */
    audit = fx_adt(&f, "Audit", u, 1);
    td = td_of(&f, audit);
    td->flags |= ADF_HAS_DROP;
    {
        const Type *T = ty_param(tc, audit, 0);

        tyfix_field(&f.tf, td, "x", ty_own(tc, T));
    }
    sd = fx_sat_decl(&f, u, 1);
    {
        const Type *sat_t = ty_param(tc, sd, 0);

        add_drop_sat(&f, rd, u, sd, audit, &sat_t, 1, NULL, 0, 0);
    }
    arg = ty_ref(tc, ra, i32);
    t = ty_adt(tc, audit, &arg, 1, NULL, 0, NULL, 0);

    /* own(Audit(ref(a, i32))): own recurses into T's own drop usage. */
    ck_count(tc, ty_own(tc, t), 1);
    ck_drop(&f, ty_own(tc, t), (const uint8_t[]){ 1 }, 1);

    /* Held(a, T) has no data and no drop: neither its lifetime nor T's slots
       are live. */
    held = fx_adt(&f, "Held", u, 1);
    td = td_of(&f, held);
    td->flags |= ADF_HELD;
    hargs[0] = ty_ref(tc, rb, i32);
    t = ty_adt(tc, held, hargs, 1, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 2);
    ck_drop(&f, t, (const uint8_t[]){ 0, 0 }, 2);

    /* Recursive drop profile: Rec(a) = { next: own(Rec(a)), g: Scratch(a) }.
       The fixed point propagates the guard's live lifetime through the
       recursive field; RecPlain(a) = { next: own(RecPlain(a)) } stays dead. */
    rec = fx_adt(&f, "Rec", u, 0);
    td = td_of(&f, rec);
    tyfix_field(&f.tf, td, "next",
                ty_own(tc, ty_adt(tc, rec, NULL, 0,
                                  (const Region *[]){ vreg(&f, 0) }, 1,
                                  NULL, 0)));
    /* Scratch(a) declared inline for the field. */
    {
        Decl scratch = fx_adt(&f, "Scratch", u, 0);
        TyFixDecl *std = td_of(&f, scratch);
        Decl ssd;

        std->flags |= ADF_HAS_DROP;
        ssd = fx_sat_decl(&f, u, 1);
        add_drop_sat(&f, rd, u, ssd, scratch, NULL, 0,
                     (const Region *[]){ ra }, 1, 0);
        tyfix_field(&f.tf, td, "g",
                    ty_adt(tc, scratch, NULL, 0,
                           (const Region *[]){ vreg(&f, 0) }, 1, NULL, 0));
    }
    t = ty_adt(tc, rec, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 1);
    ck_drop(&f, t, (const uint8_t[]){ 1 }, 1);

    rec_plain = fx_adt(&f, "RecPlain", u, 0);
    td = td_of(&f, rec_plain);
    tyfix_field(&f.tf, td, "next",
                ty_own(tc, ty_adt(tc, rec_plain, NULL, 0,
                                  (const Region *[]){ vreg(&f, 0) }, 1,
                                  NULL, 0)));
    t = ty_adt(tc, rec_plain, NULL, 0, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 1);
    ck_drop(&f, t, (const uint8_t[]){ 0 }, 1);

    fx_free(&f);
}

/* A drop-bearing declaration with no implementation table entry is read
 * conservatively: every slot live. */
static void drop_conservative(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    Decl orphan;
    const Type *i32, *arg, *t;
    const Region *ra, *rb;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);

    orphan = fx_adt(&f, "Orphan", u, 1);
    td_of(&f, orphan)->flags |= ADF_HAS_DROP;
    arg = ty_ref(tc, rb, i32);
    t = ty_adt(tc, orphan, &arg, 1, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 2);
    ck_drop(&f, t, (const uint8_t[]){ 1, 1 }, 2);

    fx_free(&f);
}

/* SI-067: the may_dangle bit index is the parameter's position in the
 * implementation's whole generics list (a leading lifetime shifts T's bit). */
static void drop_may_dangle_bit(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    ReqId rd;
    Decl gd_ok, gd_bad, sd;
    const Type *i32, *arg, *pat_t, *t;
    const Region *ra, *rb;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    ra = vreg(&f, 0);
    rb = vreg(&f, 1);
    rd = fx_prelude_req(&f, PR_DROP, 1);

    /* may_dangle bit 1 (T is parameter 1 after the lifetime at 0). */
    gd_ok = fx_adt(&f, "GdOk", u, 1);
    td_of(&f, gd_ok)->flags |= ADF_HAS_DROP;
    sd = fx_sat_decl(&f, u, 2);
    pat_t = ty_param(tc, sd, 1);
    add_drop_sat(&f, rd, u, sd, gd_ok, &pat_t, 1,
                 (const Region *[]){ ra }, 1, 1u << 1);
    arg = ty_ref(tc, rb, i32);
    t = ty_adt(tc, gd_ok, &arg, 1, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 2);
    ck_drop(&f, t, (const uint8_t[]){ 1, 0 }, 2);

    /* Bit 0 names the lifetime parameter, not T: T is not may_dangle. */
    gd_bad = fx_adt(&f, "GdBad", u, 1);
    td_of(&f, gd_bad)->flags |= ADF_HAS_DROP;
    sd = fx_sat_decl(&f, u, 2);
    pat_t = ty_param(tc, sd, 1);
    add_drop_sat(&f, rd, u, sd, gd_bad, &pat_t, 1,
                 (const Region *[]){ ra }, 1, 1u << 0);
    t = ty_adt(tc, gd_bad, &arg, 1, (const Region *[]){ ra }, 1, NULL, 0);
    ck_count(tc, t, 2);
    ck_drop(&f, t, (const uint8_t[]){ 1, 1 }, 2);

    fx_free(&f);
}

/* ---- the wired TyView ---- */

static void tyview_real_wiring(void) {
    Fx f;
    FxUnit *u;
    TyCtx *tc;
    ReqId rd;
    CheckCx cx;
    const TyView *tv;
    Decl ds, vec, sd;
    TyFixDecl *td;
    const Type *i32, *T, *args[1], *sapp, *vapp, *arg;
    const Region *rgs[1];
    SirSlot raw[4], via[4];
    uint8_t mask[4];
    uint32_t nr, nv;

    fx_new(&f);
    u = fx_unit(&f, "user.craft");
    tc = f.tf.tc;
    i32 = fx_prim(&f, P_I32);
    rd = fx_prelude_req(&f, PR_DROP, 1);

    /* S(a, T) { x: ref(a, T) } gives two slots; Vec(T) may_dangle gives a
       one-slot drop mask of 0. */
    ds = fx_adt(&f, "S", u, 1);
    td = td_of(&f, ds);
    T = ty_param(tc, ds, 0);
    tyfix_field(&f.tf, td, "x", ty_ref(tc, vreg(&f, 0), T));

    vec = fx_adt(&f, "Vec", u, 1);
    td = td_of(&f, vec);
    td->flags |= ADF_HAS_DROP;
    T = ty_param(tc, vec, 0);
    tyfix_field(&f.tf, td, "buf", ty_own(tc, T));
    sd = fx_sat_decl(&f, u, 1);
    {
        const Type *sat_t = ty_param(tc, sd, 0);

        add_drop_sat(&f, rd, u, sd, vec, &sat_t, 1, NULL, 0, 1u << 0);
    }

    args[0] = ty_ref(tc, vreg(&f, 1), i32);
    rgs[0] = vreg(&f, 0);
    sapp = ty_adt(tc, ds, args, 1, rgs, 1, NULL, 0);
    arg = ty_ref(tc, vreg(&f, 0), i32);
    vapp = ty_adt(tc, vec, &arg, 1, NULL, 0, NULL, 0);

    memset(&cx, 0, sizeof cx);
    cx.tc = tc;
    cx.gen = f.g;
    tv = tyview_real(&cx, NULL);
    CHECK(tv != NULL);
    CHECK(tv->cx != NULL);
    CHECK(tv->slots != NULL);
    CHECK(tv->drop_slots != NULL);

    nr = ty_slots(tc, sapp, raw, 4);
    nv = tv->slots(tv->cx, (SirTy)sapp, via, 4);
    CHECK_EQ_INT(nr, 2);
    CHECK_EQ_INT(nv, nr);
    CHECK_EQ_INT(via[0].kind, SRK_PARAM);
    CHECK_EQ_INT(via[0].id, 0);
    CHECK_EQ_INT(via[0].var, SV_CO);
    CHECK_EQ_INT(via[1].id, 1);
    CHECK_EQ_INT(via[1].var, SV_CO);
    CHECK_EQ_INT(tv->slots(tv->cx, (SirTy)sapp, NULL, 0), nr);
    CHECK_EQ_INT(tv->slots(tv->cx, (SirTy)sapp, via, 1), nr);
    CHECK_EQ_INT(via[0].id, 0);

    memset(mask, 0xAA, sizeof mask);
    nv = tv->drop_slots(tv->cx, (SirTy)vapp, mask, 4);
    CHECK_EQ_INT(nv, 1);
    CHECK_EQ_INT(mask[0], 0);
    CHECK_EQ_INT(tv->drop_slots(tv->cx, (SirTy)vapp, NULL, 0), 1);

    /* No GenCtx: slots still work, while a drop-bearing declaration with no
       implementation table is read conservatively (every slot live). */
    cx.gen = NULL;
    tv = tyview_real(&cx, NULL);
    CHECK(tv != NULL);
    CHECK_EQ_INT(tv->slots(tv->cx, (SirTy)sapp, via, 4), 2);
    mask[0] = 0xAA;
    CHECK_EQ_INT(tv->drop_slots(tv->cx, (SirTy)vapp, mask, 4), 1);
    CHECK_EQ_INT(mask[0], 1);

    /* Missing TyCtx: the factory returns NULL. */
    memset(&cx, 0, sizeof cx);
    CHECK(tyview_real(&cx, NULL) == NULL);
    CHECK(tyview_real(NULL, NULL) == NULL);

    fx_free(&f);
}

int main(void) {
    slots_leaves_and_borrows();
    slots_fn_and_closures();
    slots_adt_order();
    slots_dyn();
    slots_capacity();
    drop_vec_and_audit();
    drop_guard_and_fields();
    drop_leaf_borrows();
    drop_own_held_and_recursion();
    drop_conservative();
    drop_may_dangle_bit();
    tyview_real_wiring();
    TEST_MAIN_END();
}
