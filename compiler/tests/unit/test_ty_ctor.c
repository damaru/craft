#include "harness.h"

#include <string.h>

#include "base/codes.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "syntax/ast.h"
#include "tyfix.h"

/* B43 owns typeof; this test reaches ty_elab only through the constructors. */
const Type *tc_resolve_typeof(Tc *tc, HirTy *ht, TypeofCx cx) {
    (void)cx;
    return tc_err(tc, ht->pos, E_399, "typeof is not installed in this test");
}

static HirTy *ty_new(TyFix *f, HirTyKind k) {
    HirTy *t = arena_alloc(f->arena, sizeof *t);

    memset(t, 0, sizeof *t);
    t->kind = k;
    t->pos = f->at;
    return t;
}

static HirTy *ty_path(TyFix *f, const char *name) {
    HirDef *d = arena_alloc(f->arena, sizeof *d);
    HirTy *t;

    memset(d, 0, sizeof *d);
    d->kind = DK_PRIM;
    d->name = intern(f->names, name, strlen(name));
    t = ty_new(f, HT_NAME);
    t->def = d;
    return t;
}

static HirTy *ty_prefix(TyFix *f, HirTy *inner, Node *n, uint32_t aux, const char *word) {
    HirTy *t = ty_new(f, aux == TYPFX_CONST ? HT_CONST : HT_NAME);

    memset(n, 0, sizeof *n);
    n->kind = NK_TY_PREFIX;
    n->aux = aux;
    if (word)
        n->name = intern(f->names, word, strlen(word));
    t->inner = inner;
    t->ast = n;
    return t;
}

static HirTy *ty_ctor_app(TyFix *f, const char *name, HirTy **args, uint32_t n) {
    HirDef *d = arena_alloc(f->arena, sizeof *d);
    HirTy *t = ty_new(f, HT_NAME);

    memset(d, 0, sizeof *d);
    d->kind = DK_CTOR;
    d->name = intern(f->names, name, strlen(name));
    t->def = d;
    t->args.v = args;
    t->args.n = n;
    return t;
}

static HirTy *ty_const_val(TyFix *f, uint64_t v) {
    HirExpr *e = arena_alloc(f->arena, sizeof *e);
    HirTy *t;

    memset(e, 0, sizeof *e);
    e->kind = HX_INT;
    e->lit.u.i.mag = v;
    t = ty_new(f, HT_VALUE);
    t->expr = e;
    return t;
}

int main(void) {
    TyFix f;
    Tc *tc;
    const Type *r;
    Node n;
    int base;

    tyfix_new(&f);
    tc = tc_new(NULL, f.tc, f.names, f.diags);

    /* own T, &T, ^T */
    r = ty_ctor(tc, ty_prefix(&f, ty_path(&f, "i32"), &n, TYPFX_WORD, "own"), TYOF_LOCAL);
    CHECK(r && r->kind == TY_OWN && ty_is_prim(r->elem, P_I32));
    r = ty_ctor(tc, ty_prefix(&f, ty_path(&f, "i32"), &n, TYPFX_AMP, NULL), TYOF_LOCAL);
    CHECK(r && r->kind == TY_REF && ty_is_prim(r->elem, P_I32));
    CHECK(r && r->rg && r->rg->k == RG_ELIDED);
    r = ty_ctor(tc, ty_prefix(&f, ty_path(&f, "i32"), &n, TYPFX_CARET, NULL), TYOF_LOCAL);
    CHECK(r && r->kind == TY_MUT && ty_is_prim(r->elem, P_I32));

    /* ptr const i32 */
    {
        HirTy *ct = ty_prefix(&f, ty_path(&f, "i32"), &n, TYPFX_CONST, NULL);
        HirTy *pt = ty_new(&f, HT_NAME);

        memset(&n, 0, sizeof n);
        n.kind = NK_TY_PREFIX;
        n.aux = TYPFX_WORD;
        n.name = intern(f.names, "ptr", 3);
        pt->inner = ct;
        pt->ast = &n;
        r = ty_ctor(tc, pt, TYOF_LOCAL);
        CHECK(r && r->kind == TY_PTR && r->elem && r->elem->kind == TY_CONST);
    }

    /* E319: own void */
    base = tc->errors;
    r = ty_ctor(tc, ty_prefix(&f, ty_path(&f, "void"), &n, TYPFX_WORD, "own"), TYOF_LOCAL);
    CHECK(r && (r->flags & TF_HAS_ERR));
    CHECK_EQ_INT(tc->errors, base + 1);

    /* E315: a bare const(T), through the outermost ty_elab scan */
    base = tc->errors;
    r = ty_elab(tc, ty_prefix(&f, ty_path(&f, "i32"), &n, TYPFX_CONST, NULL), TYOF_LOCAL);
    CHECK(r && (r->flags & TF_HAS_ERR));
    CHECK_EQ_INT(tc->errors, base + 1);

    /* vec(i32, 8), vec(bool, 4) E330, vec(i32, 3) E330, mask(4) */
    {
        HirTy *a[2];

        a[0] = ty_path(&f, "i32");
        a[1] = ty_const_val(&f, 8);
        r = ty_ctor(tc, ty_ctor_app(&f, "vec", a, 2), TYOF_LOCAL);
        CHECK(r && r->kind == TY_VEC && ty_is_prim(r->elem, P_I32));
        CHECK(r && r->len && r->len->k == CONST_VAL && r->len->val == 8);

        a[0] = ty_path(&f, "bool");
        a[1] = ty_const_val(&f, 4);
        base = tc->errors;
        r = ty_ctor(tc, ty_ctor_app(&f, "vec", a, 2), TYOF_LOCAL);
        CHECK(r && (r->flags & TF_HAS_ERR));
        CHECK_EQ_INT(tc->errors, base + 1);

        a[0] = ty_path(&f, "i32");
        a[1] = ty_const_val(&f, 3);
        base = tc->errors;
        r = ty_ctor(tc, ty_ctor_app(&f, "vec", a, 2), TYOF_LOCAL);
        CHECK(r && (r->flags & TF_HAS_ERR));
        CHECK_EQ_INT(tc->errors, base + 1);

        a[0] = ty_const_val(&f, 4);
        r = ty_ctor(tc, ty_ctor_app(&f, "mask", a, 1), TYOF_LOCAL);
        CHECK(r && r->kind == TY_MASK && r->len->val == 4);

        a[0] = ty_const_val(&f, 8);
        a[1] = ty_const_val(&f, 4);
        base = tc->errors;
        r = ty_ctor(tc, ty_ctor_app(&f, "vec", a, 2), TYOF_LOCAL);
        CHECK(r && (r->flags & TF_HAS_ERR));       /* E308: value as lane type */
        CHECK_EQ_INT(tc->errors, base + 1);
    }

    tc_free(tc);
    tyfix_free(&f);
    TEST_MAIN_END()
}
