#include "arena.h"
#include "intern.h"
#include "proof/core.h"
#include "harness.h"

#include <string.h>

static Pos np(void) {
    Pos p = { 0, 0 };
    return p;
}

static void test_hash_cons_and_alpha(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    Core *c = core_new(a, in);

    CId tu32 = core_ty_int(c, 32, false);
    CId tu32_2 = core_ty_int(c, 32, false);
    CId ti32 = core_ty_int(c, 32, true);
    CHECK(tu32 == tu32_2);
    CHECK(tu32 != ti32);

    /* Alpha-equivalence on de Bruijn binders: forall(x: u32, bvar 0 == 0)
     * equals forall(y: u32, bvar 0 == 0) by CId equality. */
    Sym sx = intern(in, "x", 1);
    Sym sy = intern(in, "y", 1);
    CId bv0 = core_mk(c, CK_BVAR, tu32, OP_NONE, 0, 0, NULL, 0, np());
    CId zero = core_mk(c, CK_LIT_INT, tu32, OP_NONE, 0, 0, NULL, 0, np());
    CId eq_kids[3] = { tu32, bv0, zero };
    CId eqp = core_mk(c, CK_EQ, core_ty_prim(c, CTY_PROP), OP_NONE, 0, 0, eq_kids, 3, np());
    CId fa_kids[2] = { tu32, eqp };
    CId fa_x = core_mk(c, CK_FORALL, core_ty_prim(c, CTY_PROP), OP_NONE, 0, sx, fa_kids, 2, np());
    CId fa_y = core_mk(c, CK_FORALL, core_ty_prim(c, CTY_PROP), OP_NONE, 0, sy, fa_kids, 2, np());
    CHECK(fa_x == fa_y);

    core_free(c);
    intern_free(in);
    arena_free(a);
}

static void test_subst_and_shift(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    Core *c = core_new(a, in);

    CId tu32 = core_ty_int(c, 32, false);
    Sym sx = intern(in, "x", 1);
    CId vx = core_mk(c, CK_VAR, tu32, OP_NONE, 1, sx, NULL, 0, np());
    CId one = core_mk(c, CK_LIT_INT, tu32, OP_NONE, 1, 0, NULL, 0, np());
    CId add_kids[2] = { vx, one };
    CId expr = core_mk(c, CK_PRIM, tu32, OP_ADD, 0, 0, add_kids, 2, np());

    CHECK(core_has_var(c, expr, 1));
    CHECK(!core_has_var(c, expr, 2));

    CId five = core_mk(c, CK_LIT_INT, tu32, OP_NONE, 5, 0, NULL, 0, np());
    CId sub = core_subst(c, expr, 1, five);
    CHECK(!core_has_var(c, sub, 1));
    CId exp_kids[2] = { five, one };
    CId expected = core_mk(c, CK_PRIM, tu32, OP_ADD, 0, 0, exp_kids, 2, np());
    CHECK(sub == expected);

    /* de Bruijn shift + bvar substitution */
    CId bv0 = core_mk(c, CK_BVAR, tu32, OP_NONE, 0, 0, NULL, 0, np());
    CId bv1 = core_mk(c, CK_BVAR, tu32, OP_NONE, 1, 0, NULL, 0, np());
    CHECK(core_shift(c, bv0, 1, 0) == bv1);
    CHECK(core_shift(c, bv0, 1, 1) == bv0);
    CHECK(core_subst_bvar(c, bv0, 0, five) == five);
    CHECK(core_subst_bvar(c, bv1, 0, five) == bv0);

    core_free(c);
    intern_free(in);
    arena_free(a);
}

static void test_str_and_types(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    Core *c = core_new(a, in);

    CId s1 = core_mk_str(c, (const uint8_t *)"hello", 5, np());
    CId s2 = core_mk_str(c, (const uint8_t *)"hello", 5, np());
    CId s3 = core_mk_str(c, (const uint8_t *)"world", 5, np());
    CHECK(s1 == s2);
    CHECK(s1 != s3);
    size_t len = 0;
    const uint8_t *p = core_str_bytes(c, s1, &len);
    CHECK(len == 5 && memcmp(p, "hello", 5) == 0);

    unsigned bits = 0;
    bool sgn = false;
    CId ti16 = core_ty_int(c, 16, true);
    CHECK(core_ty_is_int(c, ti16, &bits, &sgn) && bits == 16 && sgn);
    char buf[32];
    core_ty_text(c, ti16, buf, sizeof buf);
    CHECK(strcmp(buf, "i16") == 0);

    core_free(c);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_hash_cons_and_alpha();
    test_subst_and_shift();
    test_str_and_types();
    return sc_fails != 0;
}
