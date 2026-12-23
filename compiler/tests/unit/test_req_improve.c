#include "gfix.h"

/* M4a A30: determining improvement (improve.c, A15, Requirement 22, rules.md
   H.2, language Q185).

   For a protocol whose first argument determines the rest, once the first
   argument is concrete the other arguments are those of the unique
   implementation, so the item type of a `for` needs no annotation.  When the
   unique candidate binds an argument only through its `where` clause - the
   prelude's forwarding `Iterator(mut(a, I), T) where Iterator(I, T)` - the
   chain is followed.  None or several candidates: no improvement. */

typedef struct World {
    Fx fx;
    FxUnit *user;
    Decl vec, iter, point;
    ReqId riter, rintod, rpeq;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->vec = fx_adt(f, "Vec", w->user, 1);
    w->iter = fx_adt(f, "VecIter", w->user, 1);
    w->point = fx_adt(f, "Point", w->user, 0);
    w->riter = fx_prelude_req(f, PR_ITERATOR, 2);
    w->rintod = fx_prelude_req(f, PR_INTO_ITER, 2);
    w->rpeq = fx_req(f, "Peq", w->user, 1, (ReqId)0);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* The plain case: `Iterator(Vec(i32), ?T)` - the unique implementation says i32. */
static void direct(void) {
    World w;
    Fx *f;
    const Type *i32, *v;
    const Type **out;
    const Type *args[2];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.riter, w.user,
                                   (const Type *[]){ fx_ty(f, w.iter, i32), i32 }, 2,
                                   NULL, 0)) == 0);

    v = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    args[0] = fx_ty(f, w.iter, i32);
    args[1] = v;
    CHECK(req_improve(f->g, NULL, w.riter, args, 2, &out));
    CHECK(out != NULL);
    CHECK(out[0] == args[0]);
    CHECK(out[1] == i32);

    /* Nothing left to learn: improvement answers false and the caller keeps its
       own tuple (the host uses `out_args` only when this is true). */
    args[1] = i32;
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    /* A second argument no implementation matches improves nothing (u8 here):
       improvement reads the unique implementation, it does not invent one. */
    args[1] = fx_prim(f, P_U8);
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    /* The determining argument itself must be concrete. */
    args[0] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    args[1] = v;
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    world_close(&w);
}

/* IntoIter(mut(a, Vec(T)), VecIter(a, T)): the first argument binds T, so the
   item type comes from the candidate's own arguments. */
static void into_iter(void) {
    World w;
    Fx *f;
    Decl s;
    const Type *i32, *t;
    const Type **out;
    const Type *args[2];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    s = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, s, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s, w.rintod, w.user,
                                   (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, t)),
                                                     fx_ty(f, w.iter, t) }, 2, NULL, 0)) == 0);

    args[0] = fx_mut(f, fx_ty(f, w.vec, i32));
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(req_improve(f->g, NULL, w.rintod, args, 2, &out));
    CHECK(out[1] == fx_ty(f, w.iter, i32));

    world_close(&w);
}

/* The Q185 chain: the prelude's forwarding implementation binds the item type only
   through `where Iterator(I, T)`, and the recursion finds it one step down. */
static void forwarding_chain(void) {
    World w;
    Fx *f;
    Decl fwd;
    const Type *i32, *u8, *fi, *ft;
    const Type **out;
    const Type *args[2];
    FxWhere wh[1];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    u8 = fx_prim(f, P_U8);

    /* implement(I, T) Iterator(mut(a, I), T) where Iterator(I, T) */
    fwd = fx_sat_decl(f, f->prelude_unit, 2);
    fi = fx_param(f, fwd, 0);
    ft = fx_param(f, fwd, 1);
    wh[0] = fx_where(f, w.riter, fi, ft, NULL);
    CHECK(coh_add(f->g, fx_sat_rec(f, fwd, w.riter, f->prelude_unit,
                                   (const Type *[]){ fx_mut(f, fi), ft }, 2, wh, 1)) == 0);

    /* Nothing iterates Vec(i32) yet: the chain ends without an answer. */
    args[0] = fx_mut(f, fx_ty(f, w.vec, i32));
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    /* With Iterator(Vec(i32), i32) present, the item type is found through the
       chain. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.riter, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32), i32 }, 2,
                                   NULL, 0)) == 0);
    args[0] = fx_mut(f, fx_ty(f, w.vec, i32));
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(req_improve(f->g, NULL, w.riter, args, 2, &out));
    CHECK(out[1] == i32);

    /* A different element type is a different answer. */
    args[0] = fx_mut(f, fx_ty(f, w.vec, u8));
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    world_close(&w);
}

/* Two matching candidates improve nothing (Requirement 22 "none or several"). */
static void two_candidates(void) {
    World w;
    Fx *f;
    const Type *i32, *t;
    const Type **out;
    const Type *args[2];
    Decl gd;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);

    /* The forwarding implementation and a Vec-specific one both match
       `mut(a, Vec(i32))`; coherence would refuse the pair in a real program,
       so they are put in the table directly to exercise the rule. */
    {
        Decl fwd = fx_sat_decl(f, f->prelude_unit, 2);
        const Type *fi = fx_param(f, fwd, 0), *ft = fx_param(f, fwd, 1);
        FxWhere wh[1];

        wh[0] = fx_where(f, w.riter, fi, ft, NULL);
        fx_sat_add(f, fx_sat_rec(f, fwd, w.riter, f->prelude_unit,
                                 (const Type *[]){ fx_mut(f, fi), ft }, 2, wh, 1));
    }
    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    fx_sat_add(f, fx_sat_rec(f, gd, w.riter, w.user,
                             (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, t)), t }, 2,
                             NULL, 0));

    args[0] = fx_mut(f, fx_ty(f, w.vec, i32));
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, w.riter, args, 2, &out));

    world_close(&w);
}

/* A protocol that does not determine its first argument is never improved
   (`Peq`: no `out` parameter, H.2). */
static void non_determining(void) {
    World w;
    Fx *f;
    const Type *i32;
    const Type **out;
    const Type *args[2];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rpeq, w.user,
                                   (const Type *[]){ i32 }, 1, NULL, 0)) == 0);
    args[0] = i32;
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, w.rpeq, args, 2, &out));

    world_close(&w);
}

/* ISS-681: a user protocol with an `out` parameter is determining too.
   `protocol Peek(T: type, out Item: type)` improves `Item` from `T` once
   the input tuple is concrete, through the same unique implementation. */
static void user_out(void) {
    World w;
    Fx *f;
    const Type *i32, *u8;
    const Type **out;
    const Type *args[2];
    ReqId rpeek;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    rpeek = fx_req(f, "Peek", w.user, 2, (ReqId)0);
    CHECK_EQ_INT(req_nout(req_get(f->g, rpeek)), 0);   /* not yet: no `out` */
    fx_req_out(f, rpeek, 1);
    CHECK_EQ_INT(req_nout(req_get(f->g, rpeek)), 1);
    CHECK_EQ_INT(req_nin(req_get(f->g, rpeek)), 1);

    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rpeek, w.user,
                                   (const Type *[]){ fx_ty0(f, w.point), i32 }, 2,
                                   NULL, 0)) == 0);
    args[0] = fx_ty0(f, w.point);
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(req_improve(f->g, NULL, rpeek, args, 2, &out));
    CHECK(out[1] == i32);

    /* The input argument must be concrete; the out position may be unknown. */
    args[0] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, rpeek, args, 2, &out));

    /* An out parameter with no implementation for the input: nothing to learn. */
    u8 = fx_prim(f, P_U8);
    args[0] = fx_ty(f, w.vec, u8);
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(!req_improve(f->g, NULL, rpeek, args, 2, &out));

    world_close(&w);
}

/* ISS-681: two `out` parameters - `Graph(G, out Node, out Edge)` - improve
   both outputs from the input tuple. */
static void user_two_out(void) {
    World w;
    Fx *f;
    const Type *i32, *u8;
    const Type **out;
    const Type *args[3];
    ReqId rgraph;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    u8 = fx_prim(f, P_U8);
    rgraph = fx_req(f, "Graph", w.user, 3, (ReqId)0);
    fx_req_out(f, rgraph, 1);
    fx_req_out(f, rgraph, 2);
    CHECK_EQ_INT(req_nin(req_get(f->g, rgraph)), 1);
    CHECK_EQ_INT(req_nout(req_get(f->g, rgraph)), 2);

    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rgraph, w.user,
                                   (const Type *[]){ fx_ty0(f, w.point), i32, u8 }, 3,
                                   NULL, 0)) == 0);
    args[0] = fx_ty0(f, w.point);
    args[1] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    args[2] = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    CHECK(req_improve(f->g, NULL, rgraph, args, 3, &out));
    CHECK(out[1] == i32);
    CHECK(out[2] == u8);

    world_close(&w);
}

int main(void) {
    direct();
    into_iter();
    forwarding_chain();
    two_candidates();
    non_determining();
    user_out();
    user_two_out();
    TEST_MAIN_END();
}
