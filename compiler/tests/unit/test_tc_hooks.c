#include "harness.h"

#include <string.h>

#include "sema/tc.h"
#include "sema/traits.h"
#include "syntax/ast.h"
#include "tyfix.h"

/* B41: every registration hook must actually be reached, not merely declared.
   Each hook below counts its calls, records what it saw and returns a type the
   test can recognise, so a checker that skips its hook is caught by both the
   counter and the resulting expression type. */

static HirExpr *mk_expr(TyFix *f, uint32_t kind) {
    HirExpr *e = arena_alloc(f->arena, sizeof *e);

    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->pos = f->at;
    return e;
}

static HirDef *mk_local(TyFix *f, const Type *ty, const char *name) {
    HirDef *d = arena_alloc(f->arena, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = DK_LOCAL;
    d->name = intern(f->names, name, strlen(name));
    d->pos = f->at;
    d->ty = ty;
    return d;
}

static HirExpr *mk_path(TyFix *f, HirDef *d) {
    HirExpr *e = mk_expr(f, HX_LOCAL);

    e->def = d;
    return e;
}

static HirTy *mk_prim_ty(TyFix *f, const char *name) {
    HirDef *d = arena_alloc(f->arena, sizeof *d);
    HirTy *t = arena_alloc(f->arena, sizeof *t);

    memset(d, 0, sizeof *d);
    d->kind = DK_PRIM;
    d->name = intern(f->names, name, strlen(name));
    memset(t, 0, sizeof *t);
    t->kind = HT_NAME;
    t->pos = f->at;
    t->def = d;
    return t;
}

/* ---- TcGenHooks.param_use and the genv body driver ---- */

typedef struct GenLog {
    int n;
    ParamUse last;
    const Type *recv;
    const Type *ret;
    void *genv_want;
    bool genv_seen;
} GenLog;

static const Type *gen_param_use(void *self, Tc *tc, HirExpr *e, ParamUse use,
                                 const Type *recv) {
    GenLog *g = self;

    (void)e;
    g->n++;
    g->last = use;
    g->recv = recv;
    g->genv_seen = g->genv_want ? tc_genv(tc) == g->genv_want : true;
    return g->ret;
}

static void test_param_use(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *i32 = f->prim[P_I32];
    HirDef *pv = mk_local(f, pt, "t");
    HirDef *iv = mk_local(f, i32, "n");
    GenLog g;
    TcGenHooks hook;
    HirExpr *e;

    memset(&g, 0, sizeof g);
    g.ret = i32;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    /* unary: check_unary routes a TY_PARAM operand to param_use */
    e = mk_expr(f, HX_UNARY);
    e->op = UN_NEG;
    e->a = mk_path(f, pv);
    CHECK(check_unary(tc, e, NULL) == i32);
    CHECK_EQ_INT(g.n, 1);
    CHECK_EQ_INT((int)g.last, (int)PU_UNARY);
    CHECK(g.recv == pt);
    CHECK(e->ty == i32);

    /* binary: either operand routes; the left one is tried first */
    e = mk_expr(f, HX_BINARY);
    e->op = BIN_ADD;
    e->a = mk_path(f, pv);
    e->b = mk_path(f, iv);
    CHECK(check_binary(tc, e, NULL) == i32);
    CHECK_EQ_INT(g.n, 2);
    CHECK_EQ_INT((int)g.last, (int)PU_BINARY);
    CHECK(g.recv == pt);
    CHECK(e->ty == i32);

    /* field: a field access on a TY_PARAM base routes */
    e = mk_expr(f, HX_MEMBER);
    e->a = mk_path(f, pv);
    e->name = intern(f->names, "x", 1);
    CHECK(check_field(tc, e, NULL) == i32);
    CHECK_EQ_INT(g.n, 3);
    CHECK_EQ_INT((int)g.last, (int)PU_FIELD);
    CHECK(g.recv == pt);
    CHECK(e->ty == i32);

    /* deref: check_deref routes a TY_PARAM operand */
    e = mk_expr(f, HX_DEREF);
    e->a = mk_path(f, pv);
    CHECK(check_deref(tc, e, NULL) == i32);
    CHECK_EQ_INT(g.n, 4);
    CHECK_EQ_INT((int)g.last, (int)PU_DEREF);
    CHECK(g.recv == pt);
    CHECK(e->ty == i32);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_gen_hooks(tc, NULL);
}

static void test_genv_body(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *i32 = f->prim[P_I32];
    HirUnit u;
    HirDef *fn = arena_alloc(f->arena, sizeof *fn);
    HirDef *p = mk_local(f, pt, "t");
    HirDef **params = arena_alloc(f->arena, sizeof *params);
    HirBlock *body = arena_alloc(f->arena, sizeof *body);
    HirExpr *tail;
    GenLog g;
    TcGenHooks hook;
    int marker = 0;

    memset(&u, 0, sizeof u);
    memset(fn, 0, sizeof *fn);
    fn->kind = DK_FN;
    fn->name = intern(f->names, "gen", 3);
    fn->pos = f->at;
    fn->unit = &u;
    fn->as.fn.ret = mk_prim_ty(f, "i32");
    p->kind = DK_PARAM;
    p->parent = fn;
    params[0] = p;
    fn->as.fn.params.v = params;
    fn->as.fn.params.n = 1;

    memset(body, 0, sizeof *body);
    body->pos = f->at;
    tail = mk_expr(f, HX_UNARY);
    tail->op = UN_NEG;
    tail->a = mk_path(f, p);
    body->tail = tail;
    fn->as.fn.body = body;

    memset(&g, 0, sizeof g);
    g.ret = i32;
    g.genv_want = &marker;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    tc_set_genv(tc, &marker);
    CHECK(tc_genv(tc) == &marker);

    tc_check_fn_body(tc, fn);
    CHECK_EQ_INT((int)fn->state, (int)DS_BODY_DONE);
    CHECK_EQ_INT(g.n, 1);
    CHECK(g.genv_seen);              /* the hook saw the generic environment */
    CHECK(tail->ty == i32);          /* the body was really checked */
    CHECK(tc_genv(tc) == &marker);   /* and the environment is restored intact */

    tc_set_genv(tc, NULL);
    tc_set_gen_hooks(tc, NULL);
}

/* ---- parameter oracle ---- */

typedef struct OracleLog {
    int n;
    bool seen[3];
} OracleLog;

static bool oracle_answer(void *self, const Type *p, ParamQ q) {
    OracleLog *o = self;

    (void)p;
    o->n++;
    if ((unsigned)q < 3)
        o->seen[q] = true;
    if (q == PQ_COPY || q == PQ_ZEROABLE)
        return true;
    return false;
}

static void test_param_oracle(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    OracleLog o;

    (void)tc;
    memset(&o, 0, sizeof o);
    tyctx_set_param_oracle(f->tc, oracle_answer, &o);

    CHECK(ty_is_copy(f->tc, pt));
    CHECK(ty_is_zeroable(f->tc, pt));
    CHECK(!ty_needs_drop(f->tc, pt));
    CHECK(o.n >= 3);
    CHECK(o.seen[PQ_COPY]);
    CHECK(o.seen[PQ_ZEROABLE]);
    CHECK(o.seen[PQ_NEEDS_DROP]);

    tyctx_set_param_oracle(f->tc, NULL, NULL);
}

/* ---- DynHooks ---- */

typedef struct DynLog {
    int nunary, nbinary, nfield, ncall, ncoerce;
    const Type *ret;
    const Type *have;
    const Type *want;
    const Type *l;
    const Type *r;
    Sym name;
} DynLog;

static const Type *dyn_unary(void *self, Tc *tc, HirExpr *e, const Type *x) {
    DynLog *d = self;

    (void)tc;
    (void)e;
    d->nunary++;
    d->have = x;
    return d->ret;
}

static const Type *dyn_binary(void *self, Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    DynLog *d = self;

    (void)tc;
    (void)e;
    d->nbinary++;
    d->l = l;
    d->r = r;
    return d->ret;
}

static const Type *dyn_field(void *self, Tc *tc, HirExpr *e, const Type *base, Sym name) {
    DynLog *d = self;

    (void)tc;
    (void)e;
    d->nfield++;
    d->have = base;
    d->name = name;
    return d->ret;
}

static const Type *dyn_call(void *self, Tc *tc, HirExpr *e, const Type *callee) {
    DynLog *d = self;

    (void)tc;
    (void)e;
    d->ncall++;
    d->have = callee;
    return d->ret;
}

static bool dyn_coerce(void *self, Tc *tc, HirExpr **e, const Type *have, const Type *want) {
    DynLog *d = self;

    (void)tc;
    d->ncoerce++;
    d->have = have;
    d->want = want;
    if (e && *e)
        (*e)->ty = d->ret;
    return true;
}

static void test_dyn_hooks(TyFix *f, Tc *tc) {
    const Type *i32 = f->prim[P_I32];
    const Type *f64 = f->prim[P_F64];
    const Type *str = f->str;
    HirDef *a = mk_local(f, i32, "a");
    HirDef *b = mk_local(f, i32, "b");
    DynLog d;
    DynHooks hook;
    HirExpr *e;
    const Type *params[1];

    memset(&d, 0, sizeof d);
    memset(&hook, 0, sizeof hook);
    hook.self = &d;
    hook.unary = dyn_unary;
    hook.binary = dyn_binary;
    hook.field = dyn_field;
    hook.call = dyn_call;
    hook.coerce = dyn_coerce;
    tc_set_dyn_hooks(tc, &hook);

    d.ret = f64;
    e = mk_expr(f, HX_UNARY);
    e->op = UN_NEG;
    e->a = mk_path(f, a);
    CHECK(check_unary(tc, e, NULL) == f64);
    CHECK_EQ_INT(d.nunary, 1);
    CHECK(d.have == i32);
    CHECK(e->ty == f64);

    d.ret = f64;
    e = mk_expr(f, HX_BINARY);
    e->op = BIN_ADD;
    e->a = mk_path(f, a);
    e->b = mk_path(f, b);
    CHECK(check_binary(tc, e, NULL) == f64);
    CHECK_EQ_INT(d.nbinary, 1);
    CHECK(d.l == i32 && d.r == i32);
    CHECK(e->ty == f64);

    d.ret = f64;
    e = mk_expr(f, HX_MEMBER);
    e->a = mk_path(f, a);
    e->name = intern(f->names, "field", 5);
    CHECK(check_field(tc, e, NULL) == f64);
    CHECK_EQ_INT(d.nfield, 1);
    CHECK(d.have == i32);
    CHECK(d.name == e->name);
    CHECK(e->ty == f64);

    d.ret = f64;
    params[0] = i32;
    {
        HirDef *callee = mk_local(f, ty_fn(f->tc, params, 1, i32, 0), "callee");

        e = mk_expr(f, HX_CALL);
        e->a = mk_path(f, callee);
        CHECK(check_call(tc, e, NULL) == f64);
        CHECK_EQ_INT(d.ncall, 1);
        CHECK(d.have == callee->ty);
        CHECK(e->ty == f64);
    }

    d.ret = str;
    d.have = NULL;
    d.want = NULL;
    e = mk_path(f, a);
    e->ty = i32;
    CHECK(tc_coerce(tc, e, f64) == str);
    CHECK_EQ_INT(d.ncoerce, 1);
    CHECK(d.have == i32);
    CHECK(d.want == f64);
    CHECK(e->ty == str);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_dyn_hooks(tc, NULL);
}

/* ---- tc_register_ext ---- */

enum { TEST_EXT_KIND = HK_EXT_BASE + 7 };

static int ext_calls;
static const Type *ext_ret;

static const Type *ext_check(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)tc;
    (void)e;
    (void)ex;
    ext_calls++;
    return ext_ret;
}

static void test_register_ext(TyFix *f, Tc *tc) {
    HirExpr *e;

    ext_calls = 0;
    ext_ret = f->prim[P_I32];
    tc_register_ext(TEST_EXT_KIND, ext_check);

    e = mk_expr(f, TEST_EXT_KIND);
    CHECK(check_expr(tc, e, NULL) == f->prim[P_I32]);
    CHECK_EQ_INT(ext_calls, 1);
    CHECK(e->ty == f->prim[P_I32]);
}

int main(void) {
    TyFix f;
    Tc *tc;

    tyfix_new(&f);
    tc = tc_new(NULL, f.tc, f.names, f.diags);

    test_param_use(&f, tc);
    test_genv_body(&f, tc);
    test_param_oracle(&f, tc);
    test_dyn_hooks(&f, tc);
    test_register_ext(&f, tc);

    tc_free(tc);
    tyfix_free(&f);
    TEST_MAIN_END()
}
