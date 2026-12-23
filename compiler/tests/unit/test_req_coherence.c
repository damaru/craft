#include "gfix.h"

/* M4a A26: coherence (coherence.c, A17, rules.md H.2, language Q95/Q97/Q139).

   Two implementations of one protocol overlap when their argument tuples unify
   after the parameters of each are renamed apart; `where` clauses are ignored
   and so are lifetimes.  A determining protocol compares only its leading
   determining arguments.  A wrapped form and the unwrapped form never unify.
   An implementation the compiler already answers for is E506; a plain
   `implement Send` is E506 too (only `unsafe implement` adds to the table). */

typedef struct World {
    Fx fx;
    FxUnit *user, *other;
    Decl point, vec, iter, map;
    ReqId rshow, riter, rintod, rderef, ras_slice, ras_str, rcopy, rsend;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->other = fx_unit(f, "other.craft");
    w->point = fx_adt(f, "Point", w->user, 0);
    w->vec = fx_adt(f, "Vec", w->user, 1);
    w->iter = fx_adt(f, "VecIter", w->user, 1);
    w->map = fx_adt(f, "Map", w->user, 2);
    /* A user protocol lives in the unit that also declares the head types,
       so placement never interferes with what these cases check. */
    w->rshow = fx_req(f, "Show", w->user, 1, (ReqId)0);
    w->riter = fx_prelude_req(f, PR_ITERATOR, 2);
    w->rintod = fx_prelude_req(f, PR_INTO_ITER, 2);
    w->rderef = fx_prelude_req(f, PR_DEREF, 2);
    w->ras_slice = fx_prelude_req(f, PR_AS_SLICE, 2);
    w->ras_str = fx_prelude_req(f, PR_AS_STR, 1);
    w->rcopy = fx_prelude_req(f, PR_COPY, 1);
    w->rsend = fx_prelude_req(f, PR_SEND, 1);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* The same tuple twice, a generic form against a concrete one, and a bare
   parameter against anything: all E506 (H.2 "no overlap"). */
static void overlap(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *t, *i32, *vp;
    const Type *args[1];
    uint32_t before;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    vp = fx_ty(f, w.vec, i32);

    args[0] = i32;
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 0);
    /* exact duplicate */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);

    /* R(Vec(T)) overlaps R(Vec(i32)): unification, not equality. */
    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    args[0] = fx_ty(f, w.vec, t);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rshow, w.user, args, 1, NULL, 0)) == 0);
    args[0] = vp;
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);

    /* R(T) overlaps everything, including a type it could never be. */
    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    args[0] = t;
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rshow, w.user, args, 1, NULL, 0)) == 1);

    /* A different protocol does not overlap, even on the same type. */
    {
        ReqId rq2 = fx_req(f, "Other", w.user, 2, (ReqId)0);

        before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
        CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq2, w.user,
                                       (const Type *[]){ i32, i32 }, 2, NULL, 0)) == 0);
        CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), before);
    }

    world_close(&w);
}

/* `where` clauses never make two implementations disjoint, and lifetimes never
   distinguish two (H.2, Key decision 1). */
static void where_and_lifetimes_ignored(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *t, *i32, *vp;
    const Region *ra, *rb;
    FxWhere wh[1];

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    vp = fx_ty(f, w.vec, i32);

    /* implement(T) Show(Vec(T)) where ... - two different `where` clauses. */
    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    wh[0] = fx_where(f, w.rcopy, t, NULL);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rshow, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, t) }, 1, wh, 1)) == 0);
    {
        Decl gd2 = fx_sat_decl(f, w.user, 1);
        const Type *t2 = fx_param(f, gd2, 0);
        FxWhere none[1];

        (void)none;
        CHECK(coh_add(f->g, fx_sat_rec(f, gd2, w.rshow, w.user,
                                       (const Type *[]){ fx_ty(f, w.vec, t2) }, 1,
                                       NULL, 0)) == 1);
    }

    /* ref(a, i32) and ref(b, i32) are the same tuple. */
    ra = region_named(f->tf.tc, intern(f->tf.names, "a", 1), 0);
    rb = region_named(f->tf.tc, intern(f->tf.names, "b", 1), 1);
    {
        ReqId rq = fx_req(f, "View", w.user, 1, (ReqId)0);
        Decl gv = fx_sat_decl(f, w.user, 1);

        CHECK(coh_add(f->g, fx_sat_rec(f, gv, rq, w.user,
                                       (const Type *[]){ fx_ref_r(f, ra, fx_param(f, gv, 0)) },
                                       1, NULL, 0)) == 0);
        CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq, w.user,
                                       (const Type *[]){ fx_ref_r(f, rb, i32) }, 1,
                                       NULL, 0)) == 1);
    }
    (void)vp;

    world_close(&w);
}

/* A wrapped form and the unwrapped form never unify (H.3 "overlap through
   wrappers"), so both may exist. */
static void wrapped_never_unifies(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *t;
    ReqId rq;

    world_open(&w);
    f = &w.fx;
    rq = fx_req(f, "Own", w.user, 1, (ReqId)0);
    gd = fx_sat_decl(f, w.user, 1);
    t = fx_param(f, gd, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, rq, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, t) }, 1, NULL, 0)) == 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 1), rq, w.user,
                                   (const Type *[]){ fx_ref(f, fx_ty(f, w.vec, t)) },
                                   1, NULL, 0)) == 0);
    /* But two wrapped ones that do unify are an overlap. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 1), rq, w.user,
                                   (const Type *[]){ fx_ref(f, fx_ty(f, w.vec, t)) },
                                   1, NULL, 0)) == 1);

    world_close(&w);
}

/* Determining requirements: the first argument alone decides (Q85, Q95, Q155,
   Q139). */
static void determining(void) {
    World w;
    Fx *f;
    Decl s1, s2;
    const Type *t1, *t2, *i32, *vi;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    vi = fx_ty(f, w.iter, i32);

    /* Iterator(Vec(i32), A) and Iterator(Vec(i32), B): different item types, one
       first argument, so E506. */
    s1 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s1, w.riter, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32), i32 }, 2,
                                   NULL, 0)) == 0);
    s2 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s2, w.riter, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32), fx_prim(f, P_U8) },
                                   2, NULL, 0)) == 1);

    /* IntoIter is determining too. */
    s1 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s1, w.rintod, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32), vi }, 2,
                                   NULL, 0)) == 0);
    s2 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s2, w.rintod, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32), fx_ty(f, w.iter, i32) },
                                   2, NULL, 0)) == 1);

    /* Deref(T, U) once per T whatever U is. */
    s1 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s1, w.rderef, w.user,
                                   (const Type *[]){ fx_ty0(f, w.point), i32 }, 2, NULL, 0)) == 0);
    s2 = fx_sat_decl(f, w.user, 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, s2, w.rderef, w.user,
                                   (const Type *[]){ fx_ty0(f, w.point), fx_prim(f, P_U8) }, 2,
                                   NULL, 0)) == 1);

    /* ISS-681: a user protocol with an `out` parameter is determining on
       its input tuple: two implementations for one input overlap even when the
       out types differ. */
    {
        ReqId rpeek = fx_req(f, "Peek", w.user, 2, (ReqId)0);

        fx_req_out(f, rpeek, 1);
        CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rpeek, w.user,
                                       (const Type *[]){ fx_ty0(f, w.point), i32 }, 2,
                                       NULL, 0)) == 0);
        CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rpeek, w.user,
                                       (const Type *[]){ fx_ty0(f, w.point),
                                                         fx_prim(f, P_U8) }, 2,
                                       NULL, 0)) == 1);
    }

    /* A generic forwarding implementation and a user's: `Iterator(mut(a, I), T)`
       against `Iterator(mut(a, Vec(T)), T)` overlaps on the first argument. */
    {
        Decl g1 = fx_sat_decl(f, w.user, 2);
        const Type *i = fx_param(f, g1, 0), *it = fx_param(f, g1, 1);

        /* The forwarding implementation is a prelude entry (place 1: the
           protocol's unit; `mut(a, I)` has no head). */
        CHECK(coh_add(f->g, fx_sat_rec(f, g1, w.riter, f->prelude_unit,
                                       (const Type *[]){ fx_mut(f, i), it }, 2, NULL, 0)) == 0);
        /* A first argument with a different outer constructor does not reach
           the forwarding implementation: `Map(..)` is not `mut(a, I)`. */
        CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.riter, w.user,
                                       (const Type *[]){ fx_ty(f, w.map, i32, i32),
                                                         i32 }, 2, NULL, 0)) == 0);
        /* `mut(a, Vec(T))` matches the forwarding one (I := Vec(T)). */
        s2 = fx_sat_decl(f, w.user, 1);
        t2 = fx_param(f, s2, 0);
        CHECK(coh_add(f->g, fx_sat_rec(f, s2, w.riter, w.user,
                                       (const Type *[]){ fx_mut(f, fx_ty(f, w.vec, t2)), t2 }, 2,
                                       NULL, 0)) == 1);
        (void)t1;
    }

    world_close(&w);
}
/* A value argument with a neutral normal form (H.2, G.5.2/G.5.3): `R([n+1]i32)`
   and `R([3]i32)` are not equal - the unifier is right - but they overlap when
   n = 2, so the overlap is *possible* and is reported rather than assumed
   away.  Two distinct neutrals are assumed to unify by the rule itself. */
static void neutral_terms(void) {
    World w;
    Fx *f;
    ReqId rq;
    const Sat *a, *b, *c, *d;
    const Type *i32, *u8, *na, *nb, *closed, *other_elem;
    uint32_t before;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    u8 = fx_prim(f, P_U8);
    rq = fx_req(f, "ArrR", w.user, 1, (ReqId)0);
    na = ty_array(f->tf.tc, i32, cterm_neutral(f->tf.tc, 0x1111u));
    nb = ty_array(f->tf.tc, i32, cterm_neutral(f->tf.tc, 0x2222u));
    closed = fx_array(f, i32, 3);
    other_elem = fx_array(f, u8, 3);

    a = fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq, w.user,
                   (const Type *[]){ na }, 1, NULL, 0);
    b = fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq, w.user,
                   (const Type *[]){ closed }, 1, NULL, 0);
    c = fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq, w.user,
                   (const Type *[]){ nb }, 1, NULL, 0);
    d = fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rq, w.user,
                   (const Type *[]){ other_elem }, 1, NULL, 0);
    CHECK(coh_add(f->g, a) == 0);

    /* The strict unifier is right that a neutral term and a closed term are
       not equal; the soft walk says they may be. */
    {
        Unifier *u = unif_new(f->ar);

        CHECK(!unif_args(u, f->tf.tc, a->def, b->def, a->args, b->args, 1));
        CHECK(unif_args_possible(u, f->tf.tc, a->def, b->def, a->args, b->args, 1));
    }
    CHECK(!sat_overlap(f->g, a, b, NULL));
    CHECK_EQ_INT(sat_overlap_ex(f->g, a, b, NULL), OVERLAP_POSSIBLE);
    before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
    CHECK(coh_add(f->g, b) == 1);                   /* E506: possible overlap */
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), before + 1);

    /* Two different neutral terms: assumed to unify (G.5.2). */
    CHECK_EQ_INT(sat_overlap_ex(f->g, a, c, NULL), OVERLAP_POSSIBLE);
    CHECK(coh_add(f->g, c) == 1);

    /* A different element type can never agree, whatever the length is: the
       soft walk must not turn a real mismatch into an overlap. */
    CHECK_EQ_INT(sat_overlap_ex(f->g, a, d, NULL), OVERLAP_NONE);
    before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
    CHECK(coh_add(f->g, d) == 0);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), before);

    world_close(&w);
}

/* Q139: a type may implement `AsSlice` or `AsStr`, not both. */
static void range_view_twice(void) {
    World w;
    Fx *f;
    const Type *i32, *p;
    uint32_t before;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    p = fx_ty0(f, w.point);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.ras_slice, w.user,
                                   (const Type *[]){ p, i32 }, 2, NULL, 0)) == 0);
    before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.ras_str, w.user,
                                   (const Type *[]){ p }, 1, NULL, 0)) == 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), before + 1);
    /* A different type is free to have both. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.ras_str, w.user,
                                   (const Type *[]){ fx_ty(f, w.vec, i32) }, 1, NULL, 0)) == 0);

    world_close(&w);
}

/* The compiler's own answers: Copy/Zeroable/Integer may not be written, and a
   plain `implement Send` is E506 while `unsafe implement Send` is the way to add
   one (Requirement 10, decision R3-2, concurrency.md §3). */
static void provided(void) {
    World w;
    Fx *f;
    const Type *i32, *p, *own_i32;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    p = fx_ty0(f, w.point);
    own_i32 = fx_own(f, i32);

    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rcopy, w.user,
                                   (const Type *[]){ i32 }, 1, NULL, 0)) == 1);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rcopy, w.user,
                                   (const Type *[]){ own_i32 }, 1, NULL, 0)) == 1);
    /* A blanket `implement(T) Copy(T)` would overlap every answer. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 1), w.rcopy, w.user,
                                   (const Type *[]){ fx_param(f, fx_sat_decl(f, w.user, 1), 0) },
                                   1, NULL, 0)) == 1);

    /* Send: plain E506, unsafe accepted in the type's own unit. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rsend, w.user,
                                   (const Type *[]){ p }, 1, NULL, 0)) == 1);
    {
        Decl u = fx_sat_decl(f, w.user, 0);
        Sat *su = (Sat *)fx_sat_rec(f, u, w.rsend, w.user, (const Type *[]){ p }, 1, NULL, 0);

        su->is_unsafe = true;
        CHECK(coh_add(f->g, su) == 0);
    }
    /* The unsafe one is in the table, so a plain one in another unit is an
       overlap as well as a "must be unsafe" error - either way E506. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.other, 0), w.rsend, w.other,
                                   (const Type *[]){ p }, 1, NULL, 0)) == 1);

    world_close(&w);
}

/* coh_check_all is the link-time pass: it finds overlaps without coh_add, for
   implementations that several units' interfaces brought in. */
static void check_all(void) {
    World w;
    Fx *f;
    const Type *i32, *p;
    uint32_t before;

    world_open(&w);
    f = &w.fx;
    i32 = fx_prim(f, P_I32);
    p = fx_ty0(f, w.point);
    CHECK_EQ_INT(coh_check_all(f->g), 0);

    fx_sat_add(f, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                             (const Type *[]){ p }, 1, NULL, 0));
    fx_sat_add(f, fx_sat_rec(f, fx_sat_decl(f, w.other, 0), w.rshow, w.other,
                             (const Type *[]){ p }, 1, NULL, 0));
    before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
    CHECK_EQ_INT(coh_check_all(f->g), 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), before + 1);

    /* AsSlice + AsStr across the two requirements, again without coh_add. */
    fx_sat_add(f, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.ras_slice, w.user,
                             (const Type *[]){ fx_ty(f, w.vec, i32), i32 }, 2, NULL, 0));
    fx_sat_add(f, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.ras_str, w.user,
                             (const Type *[]){ fx_ty(f, w.vec, i32) }, 1, NULL, 0));
    before = (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
    CHECK(coh_check_all(f->g) >= 1);
    CHECK(diags_count(f->tf.diags, SEV_ERROR) > before);

    world_close(&w);
}

int main(void) {
    overlap();
    where_and_lifetimes_ignored();
    wrapped_never_unifies();
    determining();
    neutral_terms();
    range_view_twice();
    provided();
    check_all();
    TEST_MAIN_END();
}
