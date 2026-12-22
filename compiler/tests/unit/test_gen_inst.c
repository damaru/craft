#include "gfix.h"

/* M4a A24b: the instantiation table (gen_inst.c, A12, Requirement 18).

   Interned by definition, the *erased* type arguments (the `shape` pointer, so
   two calls that differ only in a lifetime are one instantiation) and the const
   arguments (so two calls that differ only in `const n` are two).  The first
   request keeps its id, its first use and its unit; M6 reads this table and
   emits the instances - M4a emits nothing. */

static void interned(void) {
    Fx fx;
    FxUnit *ua, *ub;
    Decl f;
    const Type *targs[1];
    const Type *a, *b;
    const Region *ra, *rb;
    Inst *i1, *i2;
    Pos first = { 0, 3 }, later = { 0, 9 };   /* file 0, byte offsets */

    fx_new(&fx);
    ua = fx_unit(&fx, "a.craft");
    ub = fx_unit(&fx, "b.craft");
    f = fx_decl(&fx, "g", ua, DC_FN, 1);

    targs[0] = fx_prim(&fx, P_I32);
    i1 = inst_intern(fx.g, f, targs, 1, NULL, 0, first, ua);
    i2 = inst_intern(fx.g, f, targs, 1, NULL, 0, later, ub);
    CHECK(i1 == i2);
    CHECK_EQ_INT(inst_count(fx.g), 1);
    CHECK_EQ_INT(i1->id, 1);
    CHECK(i1->first_use.off == 3);              /* the first use is kept */
    CHECK(i1->unit == ua);
    CHECK(inst_get(fx.g, 1) == i1);
    CHECK(inst_get(fx.g, 2) == NULL);

    /* A different argument is a different instantiation, with the next id. */
    targs[0] = fx_prim(&fx, P_U8);
    i2 = inst_intern(fx.g, f, targs, 1, NULL, 0, first, ua);
    CHECK(i1 != i2);
    CHECK_EQ_INT(i2->id, 2);
    CHECK_EQ_INT(inst_count(fx.g), 2);

    /* Erased: `ref(a, i32)` and `ref(b, i32)` are one instantiation. */
    ra = region_named(fx.tf.tc, intern(fx.tf.names, "a", 1), 0);
    rb = region_named(fx.tf.tc, intern(fx.tf.names, "b", 1), 1);
    a = fx_ref_r(&fx, ra, fx_prim(&fx, P_I32));
    b = fx_ref_r(&fx, rb, fx_prim(&fx, P_I32));
    targs[0] = a;
    i1 = inst_intern(fx.g, f, targs, 1, NULL, 0, first, ua);
    targs[0] = b;
    i2 = inst_intern(fx.g, f, targs, 1, NULL, 0, first, ub);
    CHECK(i1 == i2);
    CHECK_EQ_INT(i1->id, 3);
    CHECK_EQ_INT(inst_count(fx.g), 3);
    CHECK(i1->targs[0] == a->shape);            /* the erased argument is stored */

    /* A different definition is a different instantiation even with the same
       arguments. */
    {
        Decl g2 = fx_decl(&fx, "h", ua, DC_FN, 1);

        targs[0] = fx_prim(&fx, P_I32);
        i2 = inst_intern(fx.g, g2, targs, 1, NULL, 0, first, ua);
        CHECK(i2 != i1);
        CHECK_EQ_INT(inst_count(fx.g), 4);
    }

    fx_free(&fx);
}

/* `[n]T` instantiations that differ only in the const argument are two entries
   (Requirement 18), and two calls that differ only in a region are one. */
static void const_arguments(void) {
    Fx fx;
    FxUnit *u;
    Decl buf, f;
    const Type *i32, *targs[1];
    const ConstTerm *c4[1], *c8[1];
    Inst *i4, *i8;
    Pos at = { 0, 1 };

    fx_new(&fx);
    u = fx_unit(&fx, "a.craft");
    buf = fx_decl(&fx, "Buf", u, DC_ADT, 2);     /* Buf(T, const n) */
    f = fx_decl(&fx, "make", u, DC_FN, 2);
    i32 = fx_prim(&fx, P_I32);
    targs[0] = i32;
    c4[0] = cterm_val(fx.tf.tc, 4);
    c8[0] = cterm_val(fx.tf.tc, 8);

    i4 = inst_intern(fx.g, f, targs, 1, c4, 1, at, u);
    i8 = inst_intern(fx.g, f, targs, 1, c8, 1, at, u);
    CHECK(i4 != i8);
    CHECK_EQ_INT(inst_count(fx.g), 2);
    CHECK(i4->cargs[0] == c4[0]);
    CHECK_EQ_INT(i4->ncargs, 1);

    /* The same call again is the same entry. */
    CHECK(inst_intern(fx.g, f, targs, 1, c4, 1, at, u) == i4);
    CHECK_EQ_INT(inst_count(fx.g), 2);

    /* A const parameter and a value are different keys. */
    {
        const ConstTerm *np[1];

        np[0] = cterm_param(fx.tf.tc, buf, 1);
        CHECK(inst_intern(fx.g, f, targs, 1, np, 1, at, u) != i4);
        CHECK_EQ_INT(inst_count(fx.g), 3);
    }

    fx_free(&fx);
}

int main(void) {
    interned();
    const_arguments();
    TEST_MAIN_END();
}
