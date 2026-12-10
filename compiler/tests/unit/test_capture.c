#include "harness.h"
#include "tyfix.h"

#include "sema/closure.h"
#include "sema/hir_core.h"

#include <string.h>

static HirDef *mkdef(TyFix *f, const char *name, DefKind k, const Type *ty) {
    HirDef *d = arena_alloc(f->arena, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = k;
    d->name = intern(f->names, name, strlen(name));
    d->ty = ty;
    return d;
}

static HirExpr *mkexpr(TyFix *f, uint32_t kind, const Type *ty) {
    HirExpr *e = arena_alloc(f->arena, sizeof *e);

    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->ty = ty;
    return e;
}

static HirBlock *mkblock(TyFix *f) {
    HirBlock *b = arena_alloc(f->arena, sizeof *b);

    memset(b, 0, sizeof *b);
    return b;
}

static HirStmt *mkstmt(TyFix *f, uint32_t kind) {
    HirStmt *st = arena_alloc(f->arena, sizeof *st);

    memset(st, 0, sizeof *st);
    st->kind = kind;
    return st;
}

static HirExpr *mkclosure(TyFix *f, HirBlock *b, HirDef **params, uint32_t np) {
    HirExpr *e = mkexpr(f, HX_CLOSURE, NULL);

    e->block = b;
    e->params.v = params;
    e->params.n = np;
    return e;
}

static HirExpr *local(TyFix *f, HirDef *d) {
    HirExpr *e = mkexpr(f, HX_LOCAL, d->ty);

    e->def = d;
    return e;
}

static void fix(TyFix *f) { tyfix_new(f); }

int main(void) {
    TyFix f;
    Tc tc;
    HirDef *x, *y, *p;
    HirExpr *cl;
    HirBlock *b;
    CaptureSet cs;

    fix(&f);
    memset(&tc, 0, sizeof tc);
    tc.tctx = f.tc;
    tc.diags = f.diags;
    tc.names = f.names;

    /* A read of a Copy outer local captures it by copy. */
    x = mkdef(&f, "x", DK_LOCAL, f.prim[P_I32]);
    b = mkblock(&f);
    b->tail = local(&f, x);
    cl = mkclosure(&f, b, NULL, 0);
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT((int)cs.v.n, 1);
    CHECK(cs.v.v[0].var == x);
    CHECK_EQ_INT(cs.v.v[0].mode, CM_COPY);
    capture_free(&cs);

    /* A by-value read of a non-Copy outer local moves it. */
    y = mkdef(&f, "y", DK_LOCAL, ty_mut(f.tc, region_elided(f.tc), f.prim[P_I32]));
    b = mkblock(&f);
    b->tail = local(&f, y);
    cl = mkclosure(&f, b, NULL, 0);
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT((int)cs.v.n, 1);
    CHECK_EQ_INT(cs.v.v[0].mode, CM_MOVE);
    capture_free(&cs);

    /* A write to an outer local is an exclusive capture. */
    x = mkdef(&f, "x", DK_LOCAL, f.prim[P_I32]);
    b = mkblock(&f);
    b->stmts.v = arena_alloc(f.arena, sizeof *b->stmts.v);
    b->stmts.v[0] = mkstmt(&f, HS_ASSIGN);
    b->stmts.v[0]->e = local(&f, x);
    b->stmts.v[0]->init = mkexpr(&f, HX_INT, f.prim[P_I32]);
    b->stmts.n = 1;
    cl = mkclosure(&f, b, NULL, 0);
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT((int)cs.v.n, 1);
    CHECK_EQ_INT(cs.v.v[0].mode, CM_EXCLUSIVE);
    capture_free(&cs);

    /* Outer locals, the closure's own parameter and locals declared in the
       body are not captures; repeated uses deduplicate in source order. */
    x = mkdef(&f, "x", DK_LOCAL, f.prim[P_I32]);
    y = mkdef(&f, "y", DK_LOCAL, f.prim[P_I32]);
    p = mkdef(&f, "p", DK_PARAM, f.prim[P_I32]);
    b = mkblock(&f);
    b->stmts.v = arena_alloc(f.arena, 2 * sizeof *b->stmts.v);
    b->stmts.v[0] = mkstmt(&f, HS_EXPR);
    b->stmts.v[0]->e = local(&f, x);
    b->stmts.v[1] = mkstmt(&f, HS_LET);
    b->stmts.v[1]->pat = arena_alloc(f.arena, sizeof *b->stmts.v[1]->pat);
    memset(b->stmts.v[1]->pat, 0, sizeof *b->stmts.v[1]->pat);
    b->stmts.v[1]->pat->kind = HP_BIND;
    b->stmts.v[1]->pat->def = y;
    b->stmts.v[1]->init = local(&f, p);
    b->stmts.n = 2;
    b->tail = local(&f, x);
    {
        HirDef **pv = arena_alloc(f.arena, sizeof *pv);

        pv[0] = p;
        cl = mkclosure(&f, b, pv, 1);
    }
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT((int)cs.v.n, 1);
    CHECK(cs.v.v[0].var == x);
    capture_free(&cs);

    /* A nested closure's captures propagate to the outer closure over an
       outer variable, but not over a local of the outer body. */
    x = mkdef(&f, "x", DK_LOCAL, f.prim[P_I32]);
    y = mkdef(&f, "y", DK_LOCAL, f.prim[P_I32]);
    b = mkblock(&f);
    {
        HirBlock *inner = mkblock(&f);
        HirExpr *nested;

        inner->tail = local(&f, x);
        nested = mkclosure(&f, inner, NULL, 0);
        b->tail = nested;
    }
    cl = mkclosure(&f, b, NULL, 0);
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT((int)cs.v.n, 1);
    CHECK(cs.v.v[0].var == x);
    CHECK_EQ_INT(cs.v.v[0].mode, CM_COPY);
    capture_free(&cs);

    /* An explicit entry the body does not use is E300. */
    x = mkdef(&f, "x", DK_LOCAL, f.prim[P_I32]);
    y = mkdef(&f, "y", DK_LOCAL, f.prim[P_I32]);
    b = mkblock(&f);
    b->tail = local(&f, x);
    cl = mkclosure(&f, b, NULL, 0);
    cl->caps = arena_alloc(f.arena, sizeof *cl->caps);
    cl->caps[0].var = y;
    cl->caps[0].mode = HCAP_DEFAULT;
    cl->caps[0].pos = (Pos){0, 0};
    cl->ncaps = 1;
    cl->caps_written = true;
    tc.errors = 0;
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT(tc.errors, 1);
    capture_free(&cs);

    /* An entry whose mode disagrees with the body's use is E300. */
    b = mkblock(&f);
    b->tail = local(&f, x);
    cl = mkclosure(&f, b, NULL, 0);
    cl->caps = arena_alloc(f.arena, sizeof *cl->caps);
    cl->caps[0].var = x;
    cl->caps[0].mode = HCAP_MUT;
    cl->caps[0].pos = (Pos){0, 0};
    cl->ncaps = 1;
    cl->caps_written = true;
    tc.errors = 0;
    cs = capture_analyze(&tc, cl);
    CHECK_EQ_INT(tc.errors, 1);
    capture_free(&cs);

    tyfix_free(&f);
    TEST_MAIN_END()
}
