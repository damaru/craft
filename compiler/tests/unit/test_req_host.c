#include "gfix.h"

/* M4a A31: the SatHost M3's typer queries (sat_host.c, A20, Requirement 20,
   language Q185).

   M3 owns the desugaring of `==`, `<`, indexing, `for` and `Deref` and asks
   whether a requirement holds; the host answers from the requirement tables and
   hands back the satisfaction's arguments (so a `for` learns its item type) and
   the satisfaction itself (so `op` can name the bound function).  The four
   SatResult values are M3's, and SAT_WHERE_FAILED must reach M3: it is E505
   everywhere except the "satisfies Iterator" query of §8.5, which falls through
   to IntoIter. */

typedef struct World {
    Fx fx;
    FxUnit *user;
    Decl vec, iter, peq, op, vec_equals;
    ReqId riter, rintod, rpeq;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.sc");
    w->vec = fx_adt(f, "Vec", w->user, 1);
    w->iter = fx_adt(f, "VecIter", w->user, 1);
    w->peq = fx_decl(f, "Peq", w->user, DC_REQ, 1);
    w->rpeq = fx_req_decl(f, w->peq, w->user, 1, NULL, 0);
    w->riter = fx_prelude_req(f, PR_ITERATOR, 2);
    w->rintod = fx_prelude_req(f, PR_INTO_ITER, 2);
    w->op = fx_decl(f, "equals", w->user, DC_FN, 0);
    w->vec_equals = fx_decl(f, "vec_equals", w->user, DC_FN, 0);
    sat_host_install(f->g);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* found: SAT_MATCH with the satisfaction's arguments (improved) and the
   satisfaction itself. */
static void match(void) {
    World w;
    Fx *f;
    const Type *i32, *v;
    const Type *const *out_args = NULL;
    const void *sat = NULL;
    SatResult r;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.riter, w.user,
                                   (const Type *[]){ fx_ty(f, w.iter, i32), i32 }, 2,
                                   NULL, 0)) == 0);

    r = gen_sat_host.query(NULL, f->tf.tc, w.iter /* the declaration of the requirement */,
                           (const Type *[]){ fx_ty(f, w.iter, i32), i32 }, 2, &out_args, &sat);
    (void)r;
    /* The declaration must be the requirement's, not a type: this call is the
       one M3 makes after resolving the requirement path. */
    {
        ReqId rr = req_by_decl(f->g, fx_wk_decl(f, PR_ITERATOR));

        CHECK(rr == w.riter);
    }

    /* With a real requirement declaration: */
    {
        const void *req = fx_wk_decl(f, PR_ITERATOR);
        const Type *args[2];
        const Type *var = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);

        args[0] = fx_ty(f, w.iter, i32);
        args[1] = var;
        r = gen_sat_host.query(NULL, f->tf.tc, req, args, 2, &out_args, &sat);
        CHECK_EQ_INT(r, SAT_MATCH);
        CHECK(sat != NULL);
        CHECK(out_args != NULL);
        CHECK(out_args[1] == i32);            /* the item type, improved */
        (void)v;
    }

    world_close(&w);
}

/* The four SatResult values. */
static void four_values(void) {
    World w;
    Fx *f;
    const Type *i32;
    const Type *const *out_args = NULL;
    const void *sat = NULL;
    const void *req;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    req = fx_wk_decl(f, PR_INTO_ITER);

    /* NOMATCH: nothing satisfies IntoIter(mut(a, Vec(i32)), _) yet. */
    CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, req,
                                    (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)),
                                                      fx_ty(f, w.iter, i32) }, 2,
                                    &out_args, &sat),
                 SAT_NOMATCH);
    CHECK(sat == NULL);

    /* MATCH through a satisfaction that has no `where` clause. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rintod, w.user,
                                   (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)),
                                                     fx_ty(f, w.iter, i32) }, 2,
                                   NULL, 0)) == 0);
    CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, req,
                                    (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)),
                                                      fx_ty(f, w.iter, i32) }, 2,
                                    &out_args, &sat),
                 SAT_MATCH);
    CHECK(sat != NULL);

    /* STUCK: an unsolved inference variable. */
    CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, req,
                                    (const Type *[]){ ty_var(f->tf.tc, VK_GENERAL, f->tf.at,
                                                             false),
                                                      i32 }, 2, &out_args, &sat),
                 SAT_STUCK);

    /* WHERE_FAILED: a generic candidate whose `where` clause does not hold.
       This is the Q185 shape - the forwarding Iterator - and M3 needs the
       answer, not a NOMATCH. */
    {
        Decl fwd = fx_sat_decl(f, f->prelude_unit, 2);
        const Type *fi = fx_param(f, fwd, 0), *ft = fx_param(f, fwd, 1);
        FxWhere wh[1];
        const void *ireq = fx_wk_decl(f, PR_ITERATOR);

        wh[0] = fx_where(f, w.riter, fi, ft, NULL);
        CHECK(coh_add(f->g, fx_sat_rec(f, fwd, w.riter, f->prelude_unit,
                                       (const Type *[]){ fx_mut(f, fi), ft }, 2, wh, 1)) == 0);
        CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, ireq,
                                        (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)),
                                                          i32 }, 2, &out_args, &sat),
                     SAT_WHERE_FAILED);
        CHECK(sat != NULL);                   /* the candidate, for the note */
    }

    /* A requirement declaration that is not in the table is NOMATCH. */
    CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, w.peq,
                                    (const Type *[]){ i32 }, 1, &out_args, &sat),
                 SAT_NOMATCH);

    world_close(&w);
}

/* op: the function a satisfaction binds to an operation of its requirement. */
static void bound_function(void) {
    World w;
    Fx *f;
    const Type *i32;
    const void *req;
    const void *sat = NULL;
    const Type *const *out_args = NULL;
    SatId id;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    req = w.peq;                              /* the requirement's declaration */
    fx_req_add_op(f, w.rpeq, "equals", NULL);

    id = fx_sat0(f, w.rpeq, w.user, (const Type *[]){ i32 }, 1);
    fx_sat_bind(f, id, 0, w.vec_equals);

    CHECK_EQ_INT(gen_sat_host.query(NULL, f->tf.tc, req, (const Type *[]){ i32 }, 1,
                                    &out_args, &sat),
                 SAT_MATCH);
    CHECK(sat == sat_get(f->g, id));
    CHECK(gen_sat_host.op(NULL, f->tf.tc, sat, intern(f->tf.names, "equals", 6))
          == w.vec_equals);
    /* An operation the satisfaction does not bind, or one the requirement does
       not declare, is NULL. */
    CHECK(gen_sat_host.op(NULL, f->tf.tc, sat, intern(f->tf.names, "hash", 4)) == NULL);
    CHECK(gen_sat_host.op(NULL, f->tf.tc, NULL, intern(f->tf.names, "equals", 6)) == NULL);

    world_close(&w);
}

/* After the fixture is freed the host must not answer for the stale TyCtx. */
static void forgotten(void) {
    World w;
    TyCtx *tc;

    world_open(&w);
    tc = w.fx.tf.tc;
    sat_host_forget(w.fx.g);
    CHECK_EQ_INT(gen_sat_host.query(NULL, tc, fx_wk_decl(&w.fx, PR_COPY),
                                    (const Type *[]){ fx_prim(&w.fx, P_I32) }, 1,
                                    NULL, NULL),
                 SAT_NOMATCH);
    sat_host_install(w.fx.g);                 /* restore for fx_free */
    world_close(&w);
}

int main(void) {
    match();
    four_values();
    bound_function();
    forgotten();
    TEST_MAIN_END();
}
