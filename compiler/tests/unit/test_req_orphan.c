#include "gfix.h"

/* M4a A25: where an implementation may be written (orphan.c, A11, rules.md H.3,
   language Q95/Q138).

   Place 1 is the unit that declares the protocol, place 2 the unit that
   declares the head type of the first argument.  The head is the first declared
   struct or enum reached by peeling `ref`, `mut`, `own`, `gc`, `[]T`,
   `slice_mut` and `[N]T` one at a time; reaching `ptr`, a tuple, a function or
   closure type, `dyn_*`, `str`, a primitive or a type parameter first means
   there is no head.

   A union is NOT a head: rules.md H.3 and Q138 both say "the first declared
   `struct` or `enum` constructor".  The M4 plan's Requirement 6 lists unions;
   the spec wins (reported).

   `Drop`, `Deref`, `DerefMut` and `Send`/`Sync` (RQ_UNIT_ONLY) do not move with
   the head: the type's own unit, with the declared type itself as the first
   argument, so `implement Drop(ref(a, Vec(T)))` is bad everywhere. */

typedef struct World {
    Fx fx;
    FxUnit *user, *vec_unit, *show_unit, *prelude2;
    Decl point, vec, show, un;
    ReqId rshow, rdrop, rderef, riter, rintod, ras_slice;
} World;

static void world_open(World *w) {
    Fx *f = &w->fx;

    fx_new(f);
    w->user = fx_unit(f, "user.craft");
    w->vec_unit = fx_unit(f, "std/vec.craft");
    w->show_unit = fx_unit(f, "show.craft");
    w->prelude2 = fx_unit(f, "prelude/ints.craft");
    fx_unit_prelude(f, w->prelude2);
    w->point = fx_adt(f, "Point", w->user, 0);
    w->vec = fx_adt(f, "Vec", w->vec_unit, 1);
    w->un = fx_decl(f, "U", w->user, DC_ADT, 0);
    tyfix_find(&f->tf, w->un)->flags = ADF_UNION;      /* a union, not a struct */
    w->show = fx_decl(f, "Show", w->show_unit, DC_REQ, 1);
    w->rshow = fx_req_decl(f, w->show, w->show_unit, 1, NULL, 0);
    w->rdrop = fx_prelude_req(f, PR_DROP, 1);
    w->rderef = fx_prelude_req(f, PR_DEREF, 2);
    w->riter = fx_prelude_req(f, PR_ITERATOR, 2);
    w->rintod = fx_prelude_req(f, PR_INTO_ITER, 2);
    w->ras_slice = fx_prelude_req(f, PR_AS_SLICE, 2);
}

static void world_close(World *w) {
    fx_free(&w->fx);
}

/* place 2: the head of the first argument, including `implement Show(Vec(Point))`
   belonging to Vec's unit and not to Point's (H.8). */
static void head_placement(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *args[1];
    const Type *t, *vi32;

    world_open(&w);
    f = &w.fx;
    gd = fx_sat_decl(f, w.vec_unit, 1);        /* the generic implementation's own decl */
    t = fx_param(f, gd, 0);
    vi32 = fx_ty(f, w.vec, fx_prim(f, P_I32));

    args[0] = fx_ty(f, w.vec, fx_ty0(f, w.point));
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.vec_unit, 0), w.rshow, w.vec_unit,
                                   args, 1, NULL, 0)) == 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);          /* E507 */
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), 1);

    /* place 1: the protocol's unit. */
    args[0] = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.show_unit, 0), w.rshow, w.show_unit,
                                   args, 1, NULL, 0)) == 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), 2);

    /* A generic implementation over Vec's own parameter: `implement(T) Show(Vec(T))`
       belongs to Vec's unit.  It overlaps the implementations of `Show(Vec(i32))`
       forms above, so coherence refuses it (E506) - the placement is what this
       case checks, so the unit is the fresh one. */
    args[0] = fx_ty(f, w.vec, t);
    CHECK(coh_add(f->g, fx_sat_rec(f, gd, w.rshow, w.vec_unit, args, 1, NULL, 0)) == 1);
    args[0] = vi32;

    world_close(&w);
}

/* Every wrapper of Q138, and every constructor that has no head. */
static void heads(void) {
    World w;
    Fx *f;
    Decl gd;
    Head h;
    const Type *vp, *t;
    const Type *args[1];

    world_open(&w);
    f = &w.fx;
    gd = fx_sat_decl(f, w.vec_unit, 1);
    vp = fx_ty(f, w.vec, fx_ty0(f, w.point));
    t = fx_param(f, gd, 0);

    h = orphan_head(f->g, vp);
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_ref(f, vp));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_mut(f, vp));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_own(f, vp));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_gc(f, vp));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_slice(f, vp, false));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_slice(f, vp, true));
    CHECK(h.has && h.decl == w.vec);
    h = orphan_head(f->g, fx_array(f, vp, 4));
    CHECK(h.has && h.decl == w.vec);
    /* Peeling is one deterministic walk: a wrapper of a wrapper still reaches
       Vec. */
    h = orphan_head(f->g, fx_ref(f, fx_own(f, fx_array(f, vp, 4))));
    CHECK(h.has && h.decl == w.vec);

    /* No head: a pointer is not transparent (H.3's list), nor a tuple, a
       function type, a dyn object, a primitive, str, a union or a parameter. */
    CHECK(!orphan_head(f->g, fx_ptr(f, vp)).has);
    CHECK(!orphan_head(f->g, fx_tuple(f, vp, vp, NULL)).has);
    CHECK(!orphan_head(f->g, ty_fn(f->tf.tc, (const Type *[]){ vp }, 1, fx_prim(f, P_VOID), 0)).has);
    CHECK(!orphan_head(f->g, ty_dyn(f->tf.tc, DYN_REF, w.show, (const Type *[]){ vp }, 1,
                                    region_elided(f->tf.tc), 0)).has);
    CHECK(!orphan_head(f->g, fx_prim(f, P_I32)).has);
    CHECK(!orphan_head(f->g, f->tf.str).has);
    CHECK(!orphan_head(f->g, fx_ty0(f, w.un)).has);     /* a union: spec, not plan */
    CHECK(!orphan_head(f->g, t).has);

    /* A struct with no arguments is a head (the wrapper list is about
       wrappers, not about parameters). */
    h = orphan_head(f->g, fx_ty0(f, w.point));
    CHECK(h.has && h.decl == w.point);

    /* `implement(T) Show(T)` has no head, so only the protocol's unit is
       legal; a wrapped parameter is the same. */
    args[0] = t;
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 1), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);
    args[0] = fx_ref(f, t);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 1), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), 2);

    world_close(&w);
}

/* `implement(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T))` is
   legal in Vec's unit (H.8), illegal in a user unit. */
static void prelude_head(void) {
    World w;
    Fx *f;
    Decl satdecl, iter;
    const Type *t, *l;
    const Type *args[2];

    world_open(&w);
    f = &w.fx;
    /* T is the implementation's own parameter; the lifetime is elided here (M4
       does not model a lifetime parameter's position in a type). */
    satdecl = fx_sat_decl(f, w.vec_unit, 1);
    t = fx_param(f, satdecl, 0);
    iter = fx_adt(f, "VecIter", w.vec_unit, 1);
    args[0] = fx_ref(f, fx_ty(f, w.vec, t));
    args[1] = fx_ty(f, iter, t);

    CHECK(coh_add(f->g, fx_sat_rec(f, satdecl, w.rintod, w.vec_unit, args, 2, NULL, 0)) == 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rintod, w.user,
                                   args, 2, NULL, 0)) == 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), 1);
    (void)l;

    world_close(&w);
}

/* RQ_UNIT_ONLY: the declared type itself, in its own unit, and no wrapper. */
static void unit_only(void) {
    World w;
    Fx *f;
    Decl gd;
    const Type *vp, *t;
    const Type *args[2];
    SatId id;

    world_open(&w);
    f = &w.fx;
    vp = fx_ty(f, w.vec, fx_prim(f, P_I32));
    gd = fx_sat_decl(f, w.vec_unit, 1);
    t = fx_param(f, gd, 0);

    /* Drop(Vec(i32)) in Vec's unit: legal. */
    args[0] = vp;
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.vec_unit, 0), w.rdrop, w.vec_unit,
                                   args, 1, NULL, 0)) == 0);

    /* Drop(ref(a, Vec(T))): bad even in Vec's unit - the declared type must be
       the first argument itself (rules.md H.3, last bullet). */
    args[0] = fx_ref(f, fx_ty(f, w.vec, t));
    id = fx_sat_g(f, gd, w.rdrop, w.vec_unit, args, 1, NULL, 0);
    CHECK(id != 0);
    /* coh_add re-checks; the record is already in the table, so check the
       placement function itself. */
    CHECK(orphan_place(f->g, sat_get(f->g, id)) == PLACE_BAD);

    /* Drop of a foreign type in this unit is bad; in the type's own unit it is
       fine. */
    {
        const Sat *bad = fx_sat_rec(f, fx_sat_decl(f, w.vec_unit, 0), w.rdrop, w.vec_unit,
                                    (const Type *[]){ fx_ty0(f, w.point) }, 1, NULL, 0);

        CHECK(orphan_place(f->g, bad) == PLACE_BAD);
        CHECK(coh_add(f->g, bad) == 1);
    }
    CHECK(orphan_place(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rdrop, w.user,
                                        (const Type *[]){ fx_ty0(f, w.point) }, 1, NULL, 0))
          == PLACE_OK);

    /* Deref(Point, i32) is Point's own business: legal in user.craft, E507 in
       Vec's unit.  These two are decided by place 2 alone and hold with or
       without RQ_UNIT_ONLY - the two cases below are the ones that separate
       the rule from the ordinary two-place rule (H.2/Q155). */
    args[0] = fx_ty0(f, w.point);
    args[1] = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rderef, w.user,
                                   args, 2, NULL, 0)) == 0);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.vec_unit, 0), w.rderef, w.vec_unit,
                                   args, 2, NULL, 0)) == 1);

    /* A wrapper in front of the declared type: `Deref` does not move with the
       head, so `implement Deref(ref(a, Point), i32)` is E507 even in Point's own
       unit.  Under the two-place rule alone the head of `ref(a, Point)` is
       Point, which is in user.craft, and this was accepted. */
    {
        const Sat *wrapped = fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rderef, w.user,
                                        (const Type *[]){ fx_ref(f, fx_ty0(f, w.point)),
                                                          fx_prim(f, P_I32) }, 2, NULL, 0);

        CHECK(orphan_place(f->g, wrapped) == PLACE_BAD);
        CHECK(coh_add(f->g, wrapped) == 1);
    }

    /* Place 1 is the protocol's unit, and `Deref` is declared in the
       prelude: a prelude-unit implementation is still E507 unless the first
       argument is the declared type itself.  `Vec(t)` is Vec's business, not
       the prelude's. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, f->prelude_unit, 1), w.rderef,
                                   f->prelude_unit,
                                   (const Type *[]){ fx_ty(f, w.vec, t), t }, 2,
                                   NULL, 0)) == 1);
    CHECK_EQ_INT(diags_count(f->tf.diags, SEV_ERROR), 4);

    /* DerefMut is the same rule. */
    {
        const Type *margs[2];
        ReqId rderefmut = fx_prelude_req(f, PR_DEREF_MUT, 2);

        margs[0] = fx_ref(f, fx_ty0(f, w.point));
        margs[1] = fx_prim(f, P_I32);
        CHECK(orphan_place(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), rderefmut,
                                            w.user, margs, 2, NULL, 0)) == PLACE_BAD);
    }

    world_close(&w);
}

/* All `prelude/` units count as one unit (decision R3-3). */
static void prelude_as_one_unit(void) {
    World w;
    Fx *f;
    const Type *args[1];
    ReqId rints;

    world_open(&w);
    f = &w.fx;
    /* A protocol declared in one prelude unit and implemented in another: both
       are the prelude, so it is place 1. */
    rints = fx_req(f, "FromPrelude", w.prelude2, 1, (ReqId)0);
    args[0] = fx_prim(f, P_I32);
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, f->prelude_unit, 0), rints,
                                   f->prelude_unit, args, 1, NULL, 0)) == 0);

    /* A primitive implemented for a prelude protocol only in a prelude unit:
       a user unit has no head to fall back on. */
    CHECK(coh_add(f->g, fx_sat_rec(f, fx_sat_decl(f, w.user, 0), w.rshow, w.user,
                                   args, 1, NULL, 0)) == 1);

    world_close(&w);
}

int main(void) {
    head_placement();
    heads();
    prelude_head();
    unit_only();
    prelude_as_one_unit();
    TEST_MAIN_END();
}
