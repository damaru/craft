#include "gfix.h"

/* M4a A28: the assumption environment of one definition (env.c, A16,
   Requirement 14, language §9.8, Q156).

   The environment is a definition's own `where` predicates, their prerequisite
   closure, and - only where the language gives them - implied bounds: the
   `where` of `S(params)` holds inside the methods of `S` and inside the
   implementations whose first argument is `S(params)`, nowhere else.  Facts are
   compared region-erased, like every other rule about requirements. */

typedef struct World {
    Fx fx;
    FxUnit *user;
    Decl peq, eq, ord, cell;
    ReqId rpeq, req, rord;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->peq = fx_decl(f, "PartialEq", w->user, DC_REQ, 1);
    w->eq = fx_decl(f, "Eq", w->user, DC_REQ, 1);
    w->ord = fx_decl(f, "Ord", w->user, DC_REQ, 1);
    w->cell = fx_adt(f, "Cell", w->user, 1);
    w->rpeq = fx_req_decl(f, w->peq, w->user, 1, NULL, 0);
    {
        FxWhere wh[1];
        const Type *t = fx_param(f, w->eq, 0);

        wh[0] = fx_where(f, w->rpeq, t, NULL);
        w->req = fx_req_decl(f, w->eq, w->user, 1, wh, 1);
    }
    {
        FxWhere wh[1];
        const Type *t = fx_param(f, w->ord, 0);

        wh[0] = fx_where(f, w->req, t, NULL);
        w->rord = fx_req_decl(f, w->ord, w->user, 1, wh, 1);
    }
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* Ord(T) where Eq(T) where PartialEq(T): one fact brings the chain. */
static void prerequisite_closure(void) {
    World w;
    Fx *f;
    Decl fn;
    const Type *t;
    Env *e;
    FxWhere wh[1];
    const Type *arg[1];

    world_open(&w);
    f = &w.fx;
    fn = fx_decl(f, "max", w.user, DC_FN, 1);
    t = fx_param(f, fn, 0);
    wh[0] = fx_where(f, w.rord, t, NULL);
    e = fx_env(f, wh, 1);

    arg[0] = t;
    CHECK(env_has(f->g, e, w.rord, arg, 1));
    CHECK(env_has(f->g, e, w.req, arg, 1));
    CHECK(env_has(f->g, e, w.rpeq, arg, 1));
    CHECK_EQ_INT(e->nfacts, 3);
    CHECK(e->gen && e->gen->owner == NULL);

    /* A fact the definition did not ask for is not there. */
    {
        ReqId other = fx_req(f, "Show", w.user, 1, (ReqId)0);

        CHECK(!env_has(f->g, e, other, arg, 1));
    }

    /* Adding the same predicate again changes nothing. */
    {
        Pred dup;

        dup.req = w.rpeq;
        dup.args = (const Type **)e->facts[0].args;
        dup.nargs = 1;
        dup.at = f->tf.at;
        env_add(f->g, e, &e->facts[0]);
        CHECK_EQ_INT(e->nfacts, 3);
        env_add(f->g, e, &dup);
        CHECK_EQ_INT(e->nfacts, 3);
    }

    world_close(&w);
}

/* The `where` of `S(params)` holds inside S's own methods (env_add_implied),
   substituted with the application's arguments - and nowhere else: another
   function's environment does not get it without that call. */
static void implied_bounds(void) {
    World w;
    Fx *f;
    const Type *t;
    const Type *i32, *cell_i32, *cell_t;
    Env *method, *other;
    FxWhere wh[1];
    const Type *arg[1];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    t = fx_param(f, w.cell, 0);
    cell_i32 = fx_ty(f, w.cell, i32);
    cell_t = fx_ty(f, w.cell, t);

    /* struct Cell(T: type) where PartialEq(T) */
    wh[0] = fx_where(f, w.rpeq, t, NULL);
    fx_gen_def(f, w.cell, wh, 1);
    CHECK(gen_of(f->g, w.cell) != NULL);

    /* `fn Cell.get(self: ref(Cell(T)))`: the method's environment plus the
       implied bound. */
    method = env_new(f->g, NULL);
    env_add_implied(f->g, method, cell_t);
    CHECK_EQ_INT(method->self_adt, w.cell);
    arg[0] = t;
    CHECK(env_has(f->g, method, w.rpeq, arg, 1));

    /* A function that merely takes a Cell(i32) is not inside Cell: its
       environment has facts only from its own `where`. */
    other = env_new(f->g, NULL);
    arg[0] = i32;
    CHECK(!env_has(f->g, other, w.rpeq, arg, 1));

    /* The substituted application: Cell(i32) gives PartialEq(i32), and the
       ADT's parameter itself is not what gets recorded. */
    env_add_implied(f->g, other, cell_i32);
    CHECK(env_has(f->g, other, w.rpeq, (const Type *[]){ i32 }, 1));
    CHECK(!env_has(f->g, other, w.rpeq, (const Type *[]){ t }, 1));

    /* A declaration with no Generics recorded contributes nothing. */
    {
        Env *bare = env_new(f->g, NULL);

        env_add_implied(f->g, bare, fx_ty0(f, w.ord));
        CHECK_EQ_INT(bare->nfacts, 0);
    }

    world_close(&w);
}

/* Q156 (ISS-683): env_add_implied_type walks a written type expression,
   collecting the `where` of every S(args...) in it recursively through the
   type arguments and through the constructors that wrap an element, and it
   does not claim S as the definition's own type (Env.self_adt). */
static void implied_type_walk(void) {
    World w;
    Fx *f;
    const Type *t, *i32, *cell_t, *cell_i32;
    Env *e, *e2;
    FxWhere wh[1];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    t = fx_param(f, w.cell, 0);
    cell_t = fx_ty(f, w.cell, t);
    cell_i32 = fx_ty(f, w.cell, i32);

    /* struct Cell(T: type) where PartialEq(T) */
    wh[0] = fx_where(f, w.rpeq, t, NULL);
    fx_gen_def(f, w.cell, wh, 1);

    /* Through a wrapper: ref(Cell(i32)) gives PartialEq(i32). */
    e = env_new(f->g, NULL);
    env_add_implied_type(f->g, e, fx_ref(f, cell_i32));
    CHECK(env_has(f->g, e, w.rpeq, (const Type *[]){ i32 }, 1));
    CHECK_EQ_INT(e->self_adt, NULL);

    /* Recursively through type arguments: (i32, Cell(t)) gives PartialEq(t). */
    e2 = env_new(f->g, NULL);
    env_add_implied_type(f->g, e2, fx_tuple(f, i32, cell_t, NULL));
    CHECK(env_has(f->g, e2, w.rpeq, (const Type *[]){ t }, 1));
    CHECK(!env_has(f->g, e2, w.rpeq, (const Type *[]){ i32 }, 1));
    CHECK_EQ_INT(e2->self_adt, NULL);

    world_close(&w);
}

/* Facts are compared modulo regions: `ref(a, T)` and `ref(b, T)` are one fact
   (Key decision 1, H.2 "lifetime arguments are ignored"). */
static void regions(void) {
    World w;
    Fx *f;
    const Type *i32, *ta, *tb;
    const Region *ra, *rb;
    Env *e;
    FxWhere wh[1];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    ra = region_named(f->tf.tc, intern(f->tf.names, "a", 1), 0);
    rb = region_named(f->tf.tc, intern(f->tf.names, "b", 1), 1);
    ta = fx_ref_r(f, ra, i32);
    tb = fx_ref_r(f, rb, i32);

    wh[0] = fx_where(f, w.rpeq, ta, NULL);
    e = fx_env(f, wh, 1);
    CHECK(env_has(f->g, e, w.rpeq, (const Type *[]){ tb }, 1));
    CHECK(env_has(f->g, e, w.rpeq, (const Type *[]){ ta }, 1));
    /* A different constructor is a different fact. */
    CHECK(!env_has(f->g, e, w.rpeq, (const Type *[]){ fx_mut(f, i32) }, 1));

    world_close(&w);
}

int main(void) {
    prerequisite_closure();
    implied_bounds();
    implied_type_walk();
    regions();
    TEST_MAIN_END();
}
