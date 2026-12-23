#include "gfix.h"

/* M4a A27: dispatch (dispatch.c, A18, rules.md H.4, Requirement 12,
   language Q185).

   H.4 step 2 and 3: one-way match the tuple against the candidates of the first
   argument's bucket and the headless bucket, then check the matched candidate's
   `where` clause recursively.  There is no fallback: a failed `where` clause is
   RES_WHERE_FAILED, not a second attempt.  A tuple that mentions a type
   parameter is answered from the environment and never from the table; an
   argument that is still an inference variable is RES_STUCK; re-entering a
   tuple under resolution is RES_CYCLE. */

typedef struct World {
    Fx fx;
    FxUnit *user;
    Decl vec, list, point;
    ReqId rpeq, riter, rintod;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->vec = fx_adt(f, "Vec", w->user, 1);
    w->list = fx_adt(f, "L", w->user, 1);
    w->point = fx_adt(f, "Point", w->user, 0);
    w->rpeq = fx_req(f, "Peq", w->user, 1, (ReqId)0);
    w->riter = fx_prelude_req(f, PR_ITERATOR, 2);
    w->rintod = fx_prelude_req(f, PR_INTO_ITER, 2);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* `implement(T: type) Peq(Vec(T)) where Peq(T)` with `implement Peq(i32)`: the
   generic candidate is found for Vec(i32) and its `where` clause holds; for
   Vec(str) the clause fails and dispatch says so, naming the clause. */
static void where_clause(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *t, *i32;
    Resolution res;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);

    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    {
        FxWhere wh[1];

        wh[0] = fx_where(f, w.rpeq, t, NULL);
        CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rpeq, w.user,
                                       (const Type *[]){ fx_ty(f, w.vec, t) }, 1, wh, 1)) == 0);
    }
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rpeq, w.user,
                                   (const Type *[]){ i32 }, 1, NULL, 0)) == 0);

    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ fx_ty(f, w.vec, i32) }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_FOUND);
    CHECK(res.sat == sat_get(f->g, 1));
    CHECK(res.sb.n == 1);
    CHECK(subst_get(&res.sb, gd, 0) != NULL);
    CHECK(subst_get(&res.sb, gd, 0)->ty == i32);

    /* Vec(str): the candidate matches, its `where` clause does not, and there
       is no fallback: `implement Peq(i32)` above does not make Peq(Vec(str))
       hold, and dispatch does not look for another candidate. */
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ fx_ty(f, w.vec, f->tf.str) }, 1,
                      RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_WHERE_FAILED);
    CHECK(res.sat == sat_get(f->g, 1));
    CHECK(res.failed.req == w.rpeq);
    CHECK(res.failed.nargs == 1);
    CHECK(res.failed.args[0] == f->tf.str);
    CHECK_EQ_INT(res.nchain, 1);

    /* No candidate at all: RES_NONE. */
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ fx_ty0(f, w.point) }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_NONE);
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ f->tf.str }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_NONE);

    world_close(&w);
}

/* A resolution that reaches the same tuple again is a cycle, and the chain
   names what was being resolved (Requirement 12). */
static void cycle(void) {
    World w;
    Fx *f;
    const Type *i32;
    Decl ga, gb;
    const Type *ta, *tb;
    Resolution res;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    ga = fx_sat_decl(f, w.user, 1);
    gb = fx_sat_decl(f, w.user, 1);
    ta = fx_param(f, ga, 0);
    tb = fx_param(f, gb, 0);

    /* Peq(L(T)) where Peq(Vec(T));  Peq(Vec(T)) where Peq(L(T)) */
    {
        FxWhere wa[1], wb[1];

        wa[0] = fx_where(f, w.rpeq, fx_ty(f, w.vec, ta), NULL);
        wb[0] = fx_where(f, w.rpeq, fx_ty(f, w.list, tb), NULL);
        CHECK(coh_add(f->g, fx_sat_rec(f, ga, w.rpeq, w.user,
                                       (const Type *[]){ fx_ty(f, w.list, ta) }, 1, wa, 1)) == 0);
        CHECK(coh_add(f->g, fx_sat_rec(f, gb, w.rpeq, w.user,
                                       (const Type *[]){ fx_ty(f, w.vec, tb) }, 1, wb, 1)) == 0);
    }
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ fx_ty(f, w.list, i32) }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_CYCLE);
    CHECK(res.nchain >= 1);
    CHECK(res.failed.req == w.rpeq);
    CHECK(res.failed.args[0] == fx_ty(f, w.list, i32));   /* the repeated tuple */

    world_close(&w);
}

/* A tuple with a type parameter is answered from the environment only: a
   headless `implement(U) Peq(U)` must not be taken as the answer for `Peq(T)`. */
static void abstract_tuple(void) {
    World w;
    Fx *f;
    Decl fn, gd;
    const Type *tp, *tu;
    Env *e;
    FxWhere wh[1];
    Resolution res;

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "generic", w.user, DC_FN, 1);
    tp = fx_param(f, fn, 0);
    /* A blanket implementation that would match anything. */
    gd = fx_sat_decl(f, w.user, 1);
    tu = fx_param(f, gd, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rpeq, w.user, (const Type *[]){ tu }, 1,
                                   NULL, 0)) == 0);

    /* No assumption: not implemented. */
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ tp }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_NONE);

    /* With `where Peq(T)`, the assumption answers. */
    wh[0] = fx_where(f, w.rpeq, tp, NULL);
    e = fx_env(f, wh, 1);
    res = req_resolve(f->g, e, w.rpeq, (const Type *[]){ tp }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_ASSUMED);
    CHECK(req_holds(f->g, e, w.rpeq, (const Type *[]){ tp }, 1));
    CHECK(!req_holds(f->g, NULL, w.rpeq, (const Type *[]){ tp }, 1));

    world_close(&w);
}

/* An unsolved inference variable decides nothing (Requirement 20). */
static void stuck(void) {
    World w;
    Fx *f;
    const Type *v;
    Resolution res;

    world_open(&w);
    f = &w.fx;
    v = ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false);
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ v }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_STUCK);
    /* Inside a tuple it is stuck too. */
    res = req_resolve(f->g, NULL, w.rpeq, (const Type *[]){ fx_ty(f, w.vec, v) }, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_STUCK);

    /* A determining protocol is decided by its first argument, so a variable
       in the rest does not make it stuck: that is the case improvement fills
       in (Requirement 22). */
    {
        Decl s = fx_sat_decl(f, w.user, 0);

        CHECK(coh_add(f->g, fx_sat_rec(f, s, w.riter, w.user,
                                       (const Type *[]){ fx_ty(f, w.vec, fx_prim(f, P_I32)),
                                                         fx_prim(f, P_I32) }, 2,
                                       NULL, 0)) == 0);
        res = req_resolve(f->g, NULL, w.riter,
                          (const Type *[]){ fx_ty(f, w.vec, fx_prim(f, P_I32)), v }, 2,
                          RM_STRICT);
        CHECK_EQ_INT(res.kind, RES_FOUND);
    }

    world_close(&w);
}

/* Q185: the prelude's forwarding `Iterator(mut(a, I), T) where Iterator(I, T)`
   matches `mut(a, Vec(T))`; when the inner `Iterator(Vec(T), T)` does not hold,
   strict mode says RES_WHERE_FAILED and query mode says "not implemented", which
   is what lets `for` fall through to IntoIter (§8.5).
   A tuple that only *mentions* a parameter is not an abstract leaf: the
   prelude's `implement(U: type) Iterator(Vec(U), VecIter(U))` holds for every
   `U` and must answer inside a generic body (H.4 step 2, no environment
   step). */
static void q185(void) {
    World w;
    Fx *f;
    const Type *i32, *u8;
    Decl fwd;
    const Type *fi, *ft;
    Resolution res;
    const Type *vi32;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    u8 = fx_prim(f, P_U8);
    vi32 = fx_ty(f, w.vec, i32);

    fwd = fx_sat_decl(f, f->prelude_unit, 2);
    fi = fx_param(f, fwd, 0);
    ft = fx_param(f, fwd, 1);
    {
        FxWhere wh[1];

        wh[0] = fx_where(f, w.riter, fi, ft, NULL);
        CHECK(coh_add(f->g, fx_sat_rec(f, fwd, w.riter, f->prelude_unit,
                                       (const Type *[]){ fx_mut(f, fi), ft }, 2, wh, 1)) == 0);
    }

    /* Nothing iterates a Vec yet: the forwarding candidate's `where` fails. */
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, u8)), u8 }, 2, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_WHERE_FAILED);
    CHECK(res.failed.req == w.riter);
    CHECK(res.failed.args[0] == fx_ty(f, w.vec, u8));

    /* Query mode: the same tuple is simply not implemented (Q185). */
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, u8)), u8 }, 2, RM_QUERY);
    CHECK_EQ_INT(res.kind, RES_NONE);

    /* With the Vec's own implementation in place, the same query is found - and
       strict mode agrees. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.riter,
                                   w.user, (const Type *[]){ vi32, i32 }, 2, NULL, 0)) == 0);
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, u8)), u8 }, 2, RM_QUERY);
    CHECK_EQ_INT(res.kind, RES_NONE);        /* Iterator(Vec(u8), u8) still missing */
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)), i32 }, 2, RM_QUERY);
    CHECK_EQ_INT(res.kind, RES_FOUND);

    world_close(&w);
}

/* A generic body's query about `Vec(T)`: the prelude's implementation has no
   `where` clause and applies for every `U`, so `Iterator(Vec(T), VecIter(T))`
   is the table's answer (rules.md H.4 step 2).  The environment answers only
   a leaf that the `where` recursion reaches (language §9.8, Q99), never a
   whole tuple because it mentions a parameter. */
static void generic_vec_iterator(void) {
    World w;
    Fx *f;
    Decl gd, fn, vit;
    const Type *u, *tp, *vi;
    Env *e;
    FxWhere wh[1];
    Resolution res;

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "count", w.user, DC_FN, 1);
    tp = fx_param(f, fn, 0);
    vit = fx_adt(f, "VecIter", w.user, 1);
    gd = fx_sat_decl(f, f->prelude_unit, 1);
    u = fx_param(f, gd, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.riter, f->prelude_unit,
                                   (const Type *[]){ fx_ty(f, w.vec, u),
                                                     fx_ty(f, vit, u) }, 2,
                                   NULL, 0)) == 0);
    vi = fx_ty(f, vit, tp);

    /* The body's own query: both arguments mention T, and the table answers.
       Without the fix this was RES_NONE because any mention of a parameter
       short-circuited to the (empty) environment. */
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_ty(f, w.vec, tp), vi }, 2, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_FOUND);
    CHECK(res.sat == sat_get(f->g, 1));
    CHECK(subst_get(&res.sb, gd, 0) != NULL);
    CHECK(subst_get(&res.sb, gd, 0)->ty == tp);

    /* `Iterator(Vec(T), ?I)` - the `for` shape - is decided by the first
       argument, with an inference variable in the item position. */
    res = req_resolve(f->g, NULL, w.riter,
                      (const Type *[]){ fx_ty(f, w.vec, tp),
                                        ty_var(f->tf.tc, VK_GENERAL, f->tf.at, false) }, 2,
                      RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_FOUND);

    /* With the same tuple as a `where` assumption the table still comes first:
       the environment is the fallback, not a second opinion. */
    wh[0] = fx_where(f, w.riter, fx_ty(f, w.vec, tp), vi, NULL);
    e = fx_env(f, wh, 1);
    res = req_resolve(f->g, e, w.riter,
                      (const Type *[]){ fx_ty(f, w.vec, tp), vi }, 2, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_FOUND);

    /* And a compound tuple the table cannot answer falls back to the
       assumption instead of reporting "no implementation". */
    wh[0] = fx_where(f, w.riter, fx_ty(f, w.vec, tp), fx_ty0(f, w.point), NULL);
    e = fx_env(f, wh, 1);
    res = req_resolve(f->g, e, w.riter,
                      (const Type *[]){ fx_ty(f, w.vec, tp), fx_ty0(f, w.point) }, 2,
                      RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_ASSUMED);

    world_close(&w);
}

/* Dispatch reaches IntoIter too: an implementation of `IntoIter(mut(a, Vec(T)),
   VecIter(a, T))` with the same style of `where` clause. */
static void into_iter(void) {
    World w;
    Fx *f;
    const Type *i32, *vi;
    Decl s;
    const Type *st, *sit;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    vi = fx_adt(f, "VecIter", w.user, 1);
    s = fx_sat_decl(f, w.user, 1);
    st = fx_param(f, s, 0);
    sit = fx_ty(f, vi, st);
    CHECK(coh_add(f->g, fx_sat_rec(f, s, w.rintod, w.user,
                                   (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, st)), sit }, 2,
                                   NULL, 0)) == 0);
    CHECK(req_holds(f->g, NULL, w.rintod,
                    (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)), fx_ty(f, vi, i32) }, 2));
    CHECK(!req_holds(f->g, NULL, w.rintod,
                     (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, i32)), i32 }, 2));

    world_close(&w);
}

int main(void) {
    where_clause();
    cycle();
    abstract_tuple();
    stuck();
    q185();
    q185();
    generic_vec_iterator();
    into_iter();
    TEST_MAIN_END();
}
