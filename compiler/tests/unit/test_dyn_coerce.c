#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C12: dyn_coerce (dynobj_coerce.c; generics.md §5, Q135, Q154;
   Requirements 25).

   Every DynCoerceRes outcome: the requirement must be satisfied and object
   safe, a shared borrow never becomes dyn_mut, a borrow payload never becomes
   dyn_own, the bounds written in the object type must hold of the source
   (through GenHooks.send_sync), and a `dyn_own(R + a)` coercion records one
   DynOutlives obligation of the enclosing definition (read back with
   gen_dyn_obligations). */

static ReqOp *add_op(Fx *f, ReqId id, const char *name, SelfMode self, const Type *sig) {
    Req *r = (Req *)req_get(f->g, id);
    uint32_t idx = r->nops;

    fx_req_add_op(f, id, name, sig);
    r = (Req *)req_get(f->g, id);
    r->ops[idx].self = self;
    return &r->ops[idx];
}

typedef struct World {
    Fx fx;
    FxUnit *u;
    Decl pt, reqd;
    const Type *pt_ty;
    ReqId r;                   /* safe: `speak(self: ref(T)) -> i32` */
    ReqId unsafe;              /* object-unsafe: `equals(self: ref(T), other: ref(T)) -> bool` */
    ReqId lonely;              /* safe, no satisfaction */
    Decl fn;                   /* the enclosing definition of obligations */
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;
    const Type *t, *i32, *b;
    const Type *ref_t[1], *refs[2];

    fx_new(f);
    w->u = fx_unit(f, "user.craft");
    i32 = fx_prim(f, P_I32);
    b = fx_prim(f, P_BOOL);
    w->pt = fx_adt(f, "Point", w->u, 0);
    w->pt_ty = fx_ty0(f, w->pt);
    w->fn = fx_decl(f, "checker", w->u, DC_FN, 0);

    w->r = fx_req(f, "Shape", w->u, 1, (ReqId)0);
    w->reqd = ((const Req *)req_get(f->g, w->r))->def;
    t = fx_param(f, w->reqd, 0);
    ref_t[0] = fx_ref(f, t);
    (void)add_op(f, w->r, "speak", SELF_REF, ty_fn(f->tf.tc, ref_t, 1, i32, 0));
    (void)fx_sat0(f, w->r, w->u, &w->pt_ty, 1);

    w->unsafe = fx_req(f, "Peq", w->u, 1, (ReqId)0);
    {
        Decl d = ((const Req *)req_get(f->g, w->unsafe))->def;

        t = fx_param(f, d, 0);
        refs[0] = fx_ref(f, t);
        refs[1] = fx_ref(f, t);
        (void)add_op(f, w->unsafe, "equals", SELF_REF, ty_fn(f->tf.tc, refs, 2, b, 0));
    }

    w->lonely = fx_req(f, "Lonely", w->u, 1, (ReqId)0);
    {
        Decl d = ((const Req *)req_get(f->g, w->lonely))->def;

        t = fx_param(f, d, 0);
        ref_t[0] = fx_ref(f, t);
        (void)add_op(f, w->lonely, "speak", SELF_REF, ty_fn(f->tf.tc, ref_t, 1, i32, 0));
    }
}

static void world_close(World *w) {
    gen_set_env(w->fx.g, NULL);
    fx_free(&w->fx);
}

static const Type *makes(World *w, DynKind k, Decl req, const Region *rg, uint8_t bits) {
    return ty_dyn(w->fx.tf.tc, k, req, NULL, 0, rg, bits);
}

static void outcomes(void) {
    World w;
    Fx *f;
    const Region *a;
    const Type *src;
    DynCoerce out;
    DynCoerceRes rc;

    world_open(&w);
    f = &w.fx;
    a = region_named(f->tf.tc, intern(f->tf.names, "a", 1), 0);

    /* DCO_OK for the three matching forms. */
    rc = dyn_coerce(f->g, NULL, fx_ref_r(f, a, w.pt_ty), makes(&w, DYN_REF, w.reqd, a, 0), &out,
                    NULL, f->tf.at);
    CHECK_EQ_INT(rc, DCO_OK);
    CHECK(out.vt != NULL && out.vt->req == w.r && out.vt->payload == w.pt_ty);
    CHECK_EQ_INT(out.bounds.bits, 0);
    CHECK(out.bounds.outlives == NULL);

    rc = dyn_coerce(f->g, NULL, fx_mut_r(f, a, w.pt_ty), makes(&w, DYN_MUT, w.reqd, a, 0), &out,
                    NULL, f->tf.at);
    CHECK_EQ_INT(rc, DCO_OK);
    CHECK(out.vt != NULL && out.vt->req == w.r);

    rc = dyn_coerce(f->g, NULL, fx_own(f, w.pt_ty),
                    makes(&w, DYN_OWN, w.reqd, region_static(f->tf.tc), 0), &out, NULL, f->tf.at);
    CHECK_EQ_INT(rc, DCO_OK);
    CHECK(out.vt != NULL && out.vt->req == w.r);
    CHECK(out.bounds.outlives == NULL);

    /* DCO_MODE: `own` to dyn_ref, `own` to dyn_mut, `mut` to dyn_ref, and a
       source that is not a borrow or own. */
    src = fx_own(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_MODE);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_MUT, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_MODE);
    src = fx_mut(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_MODE);
    src = w.pt_ty;
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_MODE);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, NULL, makes(&w, DYN_REF, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_MODE);
    src = fx_ref(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, w.pt_ty, &out, NULL, f->tf.at), DCO_MODE);

    /* DCO_SHARED_TO_MUT: a shared borrow never becomes dyn_mut (Q27). */
    src = fx_ref(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_MUT, w.reqd, a, 0), &out, NULL, f->tf.at),
                 DCO_SHARED_TO_MUT);
    CHECK(out.vt == NULL);

    /* DCO_BORROW_IN_OWN: a borrow payload never becomes dyn_own. */
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_OWN, w.reqd, region_static(f->tf.tc), 0),
                            &out, NULL, f->tf.at),
                 DCO_BORROW_IN_OWN);
    src = fx_mut(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_OWN, w.reqd, region_static(f->tf.tc), 0),
                            &out, NULL, f->tf.at),
                 DCO_BORROW_IN_OWN);

    /* DCO_NOT_OBJECT_SAFE: the requirement is object-unsafe, or the decl is
       not a requirement at all. */
    src = fx_ref(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, ((const Req *)req_get(f->g, w.unsafe))->def, a, 0),
                            &out, NULL, f->tf.at),
                 DCO_NOT_OBJECT_SAFE);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, w.pt, a, 0), &out, NULL, f->tf.at),
                 DCO_NOT_OBJECT_SAFE);

    /* MC-3 (SI-050): a written payload `R(P)` must name the source payload. */
    {
        const Type *other = fx_ty0(f, fx_adt(f, "Other", w.u, 0));
        const Type *match = ty_dyn(f->tf.tc, DYN_REF, w.reqd, &w.pt_ty, 1, a, 0);
        const Type *bad = ty_dyn(f->tf.tc, DYN_REF, w.reqd, &other, 1, a, 0);

        CHECK_EQ_INT(dyn_coerce(f->g, NULL, fx_ref_r(f, a, w.pt_ty), match, &out, NULL,
                                f->tf.at), DCO_OK);
        CHECK_EQ_INT(dyn_coerce(f->g, NULL, fx_ref_r(f, a, w.pt_ty), bad, &out, NULL,
                                f->tf.at), DCO_MODE);
        CHECK(out.vt == NULL);
    }

    /* DCO_NO_SAT: object-safe, but R(payload) has no satisfaction. */
    src = fx_ref(f, w.pt_ty);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, makes(&w, DYN_REF, ((const Req *)req_get(f->g, w.lonely))->def, a, 0),
                            &out, NULL, f->tf.at),
                 DCO_NO_SAT);
    CHECK(out.vt == NULL);

    world_close(&w);
}

typedef struct Hook {
    const Type *last;
    uint32_t last_k;
    bool ans;
} Hook;

static bool hook_send_sync(void *ud, const Type *t, uint32_t k) {
    Hook *h = ud;

    h->last = t;
    h->last_k = k;
    return h->ans;
}

static void bound_checks(void) {
    World w;
    Fx *f;
    Hook hk;
    const Type *src, *dyn;
    DynCoerce out;
    const Region *a;

    world_open(&w);
    f = &w.fx;
    a = region_named(f->tf.tc, intern(f->tf.names, "a", 1), 0);
    hk.last = NULL;
    hk.last_k = 0;
    hk.ans = false;
    f->g->hooks.ud = &hk;
    f->g->hooks.send_sync = hook_send_sync;

    /* dyn_ref(a, R + Send) from &x: the source `ref(a, Point)` must satisfy
       Send; the hook is asked about the source type, with PR_SEND. */
    src = fx_ref_r(f, a, w.pt_ty);
    dyn = makes(&w, DYN_REF, w.reqd, a, DB_SEND);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_BOUND);
    CHECK(hk.last == src);
    CHECK_EQ_INT(hk.last_k, PR_SEND);

    hk.ans = true;
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_OK);
    CHECK_EQ_INT(out.bounds.bits, DB_SEND);

    /* Sync bound asks PR_SYNC; both bits ask both. */
    hk.ans = false;
    dyn = makes(&w, DYN_REF, w.reqd, a, DB_SYNC);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_BOUND);
    CHECK_EQ_INT(hk.last_k, PR_SYNC);
    hk.ans = true;
    dyn = makes(&w, DYN_REF, w.reqd, a, DB_SEND | DB_SYNC);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_OK);
    CHECK_EQ_INT(out.bounds.bits, DB_SEND | DB_SYNC);

    /* dyn_own(R + Send) from own(Point): the bound is asked of own(Point). */
    hk.ans = false;
    src = fx_own(f, w.pt_ty);
    dyn = makes(&w, DYN_OWN, w.reqd, region_static(f->tf.tc), DB_SEND);
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_BOUND);
    CHECK(hk.last == src);
    hk.ans = true;
    CHECK_EQ_INT(dyn_coerce(f->g, NULL, src, dyn, &out, NULL, f->tf.at), DCO_OK);
    world_close(&w);
}

static Env *env_owned(Fx *f, Decl fn) {
    Generics *gs = fx_alloc(f, sizeof *gs);

    memset(gs, 0, sizeof *gs);
    gs->owner = fn;
    return env_new(f->g, gs);
}

static void outlives_obligation(void) {
    World w;
    Fx *f;
    const Region *a;
    const Type *dyn;
    DynCoerce out;
    const DynOutlives *obs = NULL;
    int dummy = 0;
    Decl other_fn;
    Env *e;

    world_open(&w);
    f = &w.fx;
    a = region_named(f->tf.tc, intern(f->tf.names, "a", 1), 0);
    other_fn = fx_decl(f, "other", w.u, DC_FN, 0);
    e = env_owned(f, w.fn);
    gen_set_env(f->g, e);

    /* `own(Point)` -> dyn_own(R + a): one DynOutlives for the enclosing
       definition, carrying the coercion expression, payload, bound and
       position. */
    dyn = makes(&w, DYN_OWN, w.reqd, a, 0);
    CHECK_EQ_INT(dyn_coerce(f->g, e, fx_own(f, w.pt_ty), dyn, &out, &dummy, f->tf.at), DCO_OK);
    CHECK(out.bounds.outlives == a);
    CHECK_EQ_INT(gen_dyn_obligations(f->g, w.fn, &obs), 1);
    CHECK(obs != NULL);
    if (obs) {
        CHECK(obs[0].expr == &dummy);
        CHECK(obs[0].payload == w.pt_ty);
        CHECK(obs[0].bound == a);
        CHECK_EQ_INT(obs[0].at.file, f->tf.at.file);
        CHECK_EQ_INT(obs[0].at.off, f->tf.at.off);
    }
    CHECK_EQ_INT(gen_dyn_obligations(f->g, other_fn, &obs), 0);
    CHECK(obs == NULL);

    /* A second coercion accumulates a second obligation. */
    CHECK_EQ_INT(dyn_coerce(f->g, e, fx_own(f, w.pt_ty), dyn, &out, &dummy, f->tf.at), DCO_OK);
    CHECK_EQ_INT(gen_dyn_obligations(f->g, w.fn, &obs), 2);
    CHECK(obs && obs[0].bound == a && obs[1].bound == a);

    /* dyn_own(R) without a lifetime bound records nothing. */
    CHECK_EQ_INT(dyn_coerce(f->g, e, fx_own(f, w.pt_ty),
                            makes(&w, DYN_OWN, w.reqd, region_static(f->tf.tc), 0), &out,
                            &dummy, f->tf.at),
                 DCO_OK);
    CHECK_EQ_INT(gen_dyn_obligations(f->g, w.fn, &obs), 2);

    /* A failed coercion records nothing. */
    CHECK_EQ_INT(dyn_coerce(f->g, e, fx_ref(f, w.pt_ty), dyn, &out, &dummy, f->tf.at),
                 DCO_BORROW_IN_OWN);
    CHECK_EQ_INT(gen_dyn_obligations(f->g, w.fn, &obs), 2);
    world_close(&w);
}

int main(void) {
    outcomes();
    bound_checks();
    outlives_obligation();
    TEST_MAIN_END();
}
