#include "sema/types.h"
#include "sema/tyintern.h"
#include "harness.h"

typedef struct Fix {
    Arena *a;
    Interner *names;
    TyCtx *tc;
} Fix;

static void fix_open(Fix *f) {
    f->a = arena_new();
    f->names = intern_new();
    f->tc = tyctx_new(f->a, f->names);
}

static void fix_close(Fix *f) {
    tyintern_free(tyctx_intern(f->tc));
    intern_free(f->names);
    arena_free(f->a);
}

static const Type *var(Fix *f, VarKind vk, bool scheme) {
    Pos p = {0, 0};
    return ty_var(f->tc, vk, p, scheme);
}

static const Type *var0(Fix *f) { return var(f, VK_GENERAL, false); }

static void bind(const Type *v, const Type *to) {
    v->var->bound = to;
}

static void prune_chain(Fix *f) {
    const Type *a = var0(f), *b = var0(f), *c = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);
    const Type *ptr;

    CHECK(ty_prune(a) == a);
    bind(a, b);
    bind(b, c);
    CHECK(ty_prune(a) == c);
    CHECK(ty_prune(b) == c);
    CHECK(ty_prune(c) == c);

    bind(c, i32);
    CHECK(ty_prune(a) == i32);
    CHECK(ty_prune(b) == i32);
    CHECK(ty_prune(c) == i32);

    /* chain ending in a structural node */
    a = var0(f);
    b = var0(f);
    ptr = ty_ptr(f->tc, i32);
    bind(a, b);
    bind(b, ptr);
    CHECK(ty_prune(a) == ptr);

    /* a non-variable passes through unchanged */
    CHECK(ty_prune(i32) == i32);
    CHECK(ty_prune(NULL) == NULL);
}

static void zonk_basic(Fix *f) {
    const Type *v = var0(f), *w = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);

    CHECK(ty_zonk(f->tc, NULL) == NULL);
    CHECK(ty_zonk(f->tc, i32) == i32);
    CHECK(ty_zonk(f->tc, v) == v);          /* unbound: untouched, identity */

    bind(v, i32);
    CHECK(ty_zonk(f->tc, v) == i32);

    bind(v, w);
    bind(w, i32);
    CHECK(ty_zonk(f->tc, v) == i32);        /* through the whole chain */

    v = var0(f);
    w = var0(f);
    bind(v, w);
    CHECK(ty_zonk(f->tc, v) == w);          /* ends at an unbound var */
}

static void zonk_structure(Fix *f) {
    const Type *v = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);
    const Type *ptr = ty_ptr(f->tc, v);
    const Type *z;

    z = ty_zonk(f->tc, ptr);
    CHECK(z == ptr);                        /* free subtree left alone */
    CHECK(z->flags & TF_HAS_VAR);

    bind(v, i32);
    z = ty_zonk(f->tc, ptr);
    CHECK(z == ty_ptr(f->tc, i32));
    CHECK(z != ptr);
    CHECK((z->flags & TF_HAS_VAR) == 0);

    /* nested rebuild, unbound sibling kept by identity */
    v = var0(f);
    {
        const Type *k[2];
        const Type *tup;
        const Type *u = var0(f);

        k[0] = v;                           /* stays unbound */
        k[1] = ty_ptr(f->tc, u);            /* u is bound below */
        tup = ty_tuple(f->tc, k, 2);
        bind(u, i32);
        z = ty_zonk(f->tc, tup);
        CHECK(z->n == 2);
        CHECK(z->kids[0] == v);             /* untouched free var */
        CHECK(z->kids[1] == ty_ptr(f->tc, i32));
        CHECK(z->flags & TF_HAS_VAR);
    }
}

static void zonk_fn(Fix *f) {
    const Type *v = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);
    const Type *ps[2];
    const Type *fn, *z;

    ps[0] = ty_ptr(f->tc, v);
    ps[1] = var0(f);
    fn = ty_fn(f->tc, ps, 2, v, 0);
    bind(v, i32);
    z = ty_zonk(f->tc, fn);
    CHECK(z->kind == TY_FN);
    CHECK(z->elem == i32);
    CHECK(z->kids[0] == ty_ptr(f->tc, i32));
    CHECK(z->kids[1] == ps[1]);             /* unbound var kept by identity */
    CHECK(z->flags & TF_HAS_VAR);
}

static void occurs_basic(Fix *f) {
    const Type *v = var0(f), *w = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);

    CHECK(ty_occurs(v, v));
    CHECK(!ty_occurs(v, i32));
    CHECK(!ty_occurs(v, w));
    CHECK(!ty_occurs(NULL, v));
    CHECK(!ty_occurs(v, NULL));
    CHECK(!ty_occurs(i32, v));              /* non-variable probe */
}

static void occurs_depth(Fix *f) {
    const Type *v = var0(f), *w = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);
    const Type *deep = ty_ptr(f->tc, ty_ptr(f->tc, ty_ptr(f->tc, v)));
    const Type *ps[1];

    CHECK(ty_occurs(v, deep));
    CHECK(!ty_occurs(w, deep));

    ps[0] = ty_ptr(f->tc, v);
    CHECK(ty_occurs(v, ty_fn(f->tc, ps, 1, i32, 0)));
    CHECK(!ty_occurs(w, ty_fn(f->tc, ps, 1, i32, 0)));

    {
        const Type *k[2];
        k[0] = i32;
        k[1] = ty_ptr(f->tc, v);
        CHECK(ty_occurs(v, ty_tuple(f->tc, k, 2)));
    }
}

static void occurs_through_binding(Fix *f) {
    const Type *v = var0(f), *b = var0(f), *c = var0(f);
    const Type *i32 = ty_prim(f->tc, P_I32);

    bind(b, ty_ptr(f->tc, v));
    CHECK(ty_occurs(v, b));                 /* pruned to ptr(v) */
    CHECK(!ty_occurs(c, b));

    bind(v, i32);
    CHECK(!ty_occurs(v, i32));              /* probe pruned to a non-variable */
    CHECK(!ty_occurs(v, v));
}

static void scheme_flag(Fix *f) {
    const Type *s = var(f, VK_GENERAL, true);
    const Type *u = var(f, VK_GENERAL, false);
    const Type *i32 = ty_prim(f->tc, P_I32);

    CHECK(s->var->scheme);
    CHECK(!u->var->scheme);
    CHECK(s->var->vk == VK_GENERAL);

    CHECK(ty_prune(s) == s);
    CHECK(ty_zonk(f->tc, s) == s);
    CHECK(s->var->scheme);                  /* untouched by prune/zonk */

    {
        const Type *ptr = ty_ptr(f->tc, s);
        const Type *z = ty_zonk(f->tc, ptr);
        CHECK(z == ptr);
        CHECK(z->elem->var->scheme);
    }

    bind(s, i32);
    CHECK(ty_zonk(f->tc, s) == i32);
    CHECK(s->var->scheme);                  /* binding does not clear it */
}

int main(void) {
    Fix f;

    fix_open(&f);
    prune_chain(&f);
    zonk_basic(&f);
    zonk_structure(&f);
    zonk_fn(&f);
    occurs_basic(&f);
    occurs_depth(&f);
    occurs_through_binding(&f);
    scheme_flag(&f);
    fix_close(&f);
    TEST_MAIN_END()
}
