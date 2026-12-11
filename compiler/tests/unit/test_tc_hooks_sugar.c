#include "harness.h"

#include <string.h>

#include "sema/sugar.h"
#include "sema/tc.h"
#include "sema/traits.h"
#include "syntax/ast.h"
#include "tyfix.h"

/* D23: the generic and dynamic hooks reached through the M3d sugar.
   B41 covered the direct operand checkers; this test drives the same hooks
   from the method receiver, index, index assignment and `for` paths and
   checks both the ParamUse value passed and the type the checker adopts. */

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

static HirExpr *mk_method_call(TyFix *f, HirDef *recv) {
    HirExpr *e = mk_expr(f, HX_CALL);
    HirExpr *callee = mk_expr(f, HX_MEMBER);

    callee->name = intern(f->names, "m", 1);
    callee->a = mk_path(f, recv);
    e->a = callee;
    return e;
}

/* ---- TcGenHooks.param_use from the sugar paths ---- */

typedef struct GenLog {
    int n;
    int use[PU_DEREF + 1];
    ParamUse last;
    const Type *recv;
    const Type *ret;
} GenLog;

static const Type *gen_param_use(void *self, Tc *tc, HirExpr *e, ParamUse use,
                                 const Type *recv) {
    GenLog *g = self;

    (void)tc;
    (void)e;
    g->n++;
    g->use[use]++;
    g->last = use;
    g->recv = recv;
    return g->ret;
}

static void test_param_use_method(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *f64 = f->prim[P_F64];
    const Type *mt = ty_mut(f->tc, region_elided(f->tc), pt);
    const Type *rt = ty_ref(f->tc, region_elided(f->tc), pt);
    HirDef *mv = mk_local(f, mt, "t");
    HirDef *rv = mk_local(f, rt, "r");
    GenLog g;
    TcGenHooks hook;
    HirExpr *e;

    memset(&g, 0, sizeof g);
    g.ret = f64;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    /* a method call on a `mut(T)` receiver: the receiver adjustment asks
       M4 for the type of the parameter use */
    e = mk_method_call(f, mv);
    CHECK(check_method_call(tc, e, NULL) == f64);
    CHECK_EQ_INT(g.use[PU_METHOD], 1);
    CHECK(g.recv == mt);
    CHECK(e->ty == f64);

    /* the same through a `ref(T)` receiver */
    e = mk_method_call(f, rv);
    CHECK(check_method_call(tc, e, NULL) == f64);
    CHECK_EQ_INT(g.use[PU_METHOD], 2);
    CHECK(g.recv == rt);
    CHECK(e->ty == f64);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_gen_hooks(tc, NULL);
}

static void test_param_use_index(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *f64 = f->prim[P_F64];
    HirDef *pv = mk_local(f, pt, "t");
    HirDef *kv = mk_local(f, f->prim[P_I32], "k");
    GenLog g;
    TcGenHooks hook;
    HirExpr *e;

    memset(&g, 0, sizeof g);
    g.ret = f64;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    e = mk_expr(f, HX_INDEX);
    e->a = mk_path(f, pv);
    e->b = mk_path(f, kv);
    CHECK(check_index(tc, e, NULL) == f64);
    CHECK_EQ_INT(g.use[PU_INDEX], 1);
    CHECK(g.last == PU_INDEX);
    CHECK(g.recv == pt);
    CHECK(e->ty == f64);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_gen_hooks(tc, NULL);
}

static void test_param_use_index_set(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *i64 = f->prim[P_I64];
    HirDef *pv = mk_local(f, pt, "t");
    HirDef *kv = mk_local(f, i64, "k");
    HirDef *vv = mk_local(f, i64, "v");
    HirStmt st;
    GenLog g;
    TcGenHooks hook;

    memset(&g, 0, sizeof g);
    g.ret = i64;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    memset(&st, 0, sizeof st);
    st.kind = HS_ASSIGN;
    st.pos = f->at;
    st.e = mk_expr(f, HX_INDEX);
    st.e->a = mk_path(f, pv);
    st.e->b = mk_path(f, kv);
    st.init = mk_path(f, vv);

    CHECK(index_assign(tc, &st, NULL) == f->prim[P_VOID]);
    CHECK_EQ_INT(g.use[PU_INDEX], 1);
    CHECK(g.last == PU_INDEX);
    CHECK(g.recv == pt);
    CHECK(st.e->ty == i64);
    CHECK(st.init->ty == i64);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_gen_hooks(tc, NULL);
}

static void test_param_use_for(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *u32 = f->prim[P_U32];
    HirDef *iv = mk_local(f, pt, "t");
    HirDef *bv = mk_local(f, NULL, "x");
    HirStmt st;
    GenLog g;
    TcGenHooks hook;

    memset(&g, 0, sizeof g);
    g.ret = u32;
    memset(&hook, 0, sizeof hook);
    hook.self = &g;
    hook.param_use = gen_param_use;
    tc_set_gen_hooks(tc, &hook);

    memset(&st, 0, sizeof st);
    st.kind = HS_FOR;
    st.pos = f->at;
    st.e = mk_path(f, iv);
    st.def = bv;

    CHECK(check_for_iter(tc, &st, NULL) == u32);
    CHECK_EQ_INT(g.use[PU_FOR], 1);
    CHECK(g.last == PU_FOR);
    CHECK(g.recv == pt);
    CHECK(bv->ty == u32);

    CHECK_EQ_INT(tc->errors, 0);
    tc_set_gen_hooks(tc, NULL);
}

/* ---- the parameter oracle, queried by `for` ---- */

typedef struct OracleLog {
    int n;
    bool seen[3];
    bool copy;
} OracleLog;

static bool oracle_answer(void *self, const Type *p, ParamQ q) {
    OracleLog *o = self;

    (void)p;
    o->n++;
    if ((unsigned)q < 3)
        o->seen[q] = true;
    if (q == PQ_COPY)
        return o->copy;
    if (q == PQ_ZEROABLE)
        return true;
    return false;
}

static void test_param_oracle_for(TyFix *f, Tc *tc) {
    const Type *pt = ty_param(f->tc, f->opt_decl, 0);
    const Type *arr = ty_array(f->tc, pt, cterm_val(f->tc, 4));
    HirStmt st;
    const Type *res;
    OracleLog o;

    memset(&o, 0, sizeof o);
    o.copy = true;
    tyctx_set_param_oracle(f->tc, oracle_answer, &o);

    memset(&st, 0, sizeof st);
    st.kind = HS_FOR;
    st.pos = f->at;
    st.e = mk_path(f, mk_local(f, arr, "a"));
    st.def = mk_local(f, NULL, "x");
    res = check_for_iter(tc, &st, NULL);
    CHECK(res == pt);                 /* Copy(T): the element is copied out */
    CHECK(o.n >= 1);
    CHECK(o.seen[PQ_COPY]);
    CHECK(st.def->ty == pt);

    memset(&o, 0, sizeof o);
    o.copy = false;
    tyctx_set_param_oracle(f->tc, oracle_answer, &o);
    memset(&st, 0, sizeof st);
    st.kind = HS_FOR;
    st.pos = f->at;
    st.e = mk_path(f, mk_local(f, arr, "a"));
    st.def = mk_local(f, NULL, "x");
    res = ty_prune(check_for_iter(tc, &st, NULL));
    CHECK(res && res->kind == TY_REF);   /* not Copy(T): shared borrow */
    CHECK(res && res->elem == pt);
    CHECK(o.n >= 1);
    CHECK(o.seen[PQ_COPY]);
    CHECK(st.def->ty == res);

    tyctx_set_param_oracle(f->tc, NULL, NULL);
}

/* ---- DynHooks.method, .index and .omitted ---- */

typedef struct DynLog {
    int nmethod, nindex, nomitted;
    const Type *recv;
    Sym name;
    const Type *base;
    const Type *key;
    int ctx;
    const HirDef *def;
    const Type *ret_method;
    const Type *ret_index;
    const Type *ret_omitted;
} DynLog;

static const Type *dyn_method(void *self, Tc *tc, HirExpr *e, const Type *recv,
                              Sym name) {
    DynLog *d = self;

    (void)tc;
    d->nmethod++;
    d->recv = recv;
    d->name = name;
    (void)e;
    return d->ret_method;
}

static const Type *dyn_index(void *self, Tc *tc, HirExpr *e, const Type *base,
                             const Type *key, int ctx) {
    DynLog *d = self;

    (void)tc;
    (void)e;
    d->nindex++;
    d->base = base;
    d->key = key;
    d->ctx = ctx;
    return d->ret_index;
}

static const Type *dyn_omitted(void *self, Tc *tc, const HirDef *def) {
    DynLog *d = self;

    (void)tc;
    d->nomitted++;
    d->def = def;
    return d->ret_omitted;
}

static void test_dyn_method(TyFix *f, Tc *tc) {
    const Type *i32 = f->prim[P_I32];
    const Type *f64 = f->prim[P_F64];
    HirDef *rv = mk_local(f, i32, "o");
    DynLog d;
    DynHooks hook;
    HirExpr *e;

    memset(&d, 0, sizeof d);
    d.ret_method = f64;
    memset(&hook, 0, sizeof hook);
    hook.self = &d;
    hook.method = dyn_method;
    tc_set_dyn_hooks(tc, &hook);

    e = mk_method_call(f, rv);
    CHECK(check_method_call(tc, e, NULL) == f64);
    CHECK_EQ_INT(d.nmethod, 1);
    CHECK(d.recv == i32);
    CHECK(d.name == e->a->name);
    CHECK(e->ty == f64);

    tc_set_dyn_hooks(tc, NULL);
}

static void test_dyn_index(TyFix *f, Tc *tc) {
    const Type *i32 = f->prim[P_I32];
    const Type *str = f->str;
    HirDef *bv = mk_local(f, i32, "a");
    HirDef *kv = mk_local(f, i32, "k");
    DynLog d;
    DynHooks hook;
    HirExpr *e;

    memset(&d, 0, sizeof d);
    d.ret_index = str;
    memset(&hook, 0, sizeof hook);
    hook.self = &d;
    hook.index = dyn_index;
    tc_set_dyn_hooks(tc, &hook);

    e = mk_expr(f, HX_INDEX);
    e->a = mk_path(f, bv);
    e->b = mk_path(f, kv);
    CHECK(check_index(tc, e, NULL) == str);
    CHECK_EQ_INT(d.nindex, 1);
    CHECK(d.base == i32);
    CHECK(d.key == i32);
    CHECK_EQ_INT(d.ctx, 0);
    CHECK(e->ty == str);

    CHECK(index_check(tc, e, NULL, true) == str);
    CHECK_EQ_INT(d.nindex, 2);
    CHECK_EQ_INT(d.ctx, 1);

    tc_set_dyn_hooks(tc, NULL);
}

static void test_dyn_omitted(TyFix *f, Tc *tc) {
    const Type *u32 = f->prim[P_U32];
    HirDef *d = arena_alloc(f->arena, sizeof *d);
    DynLog log;
    DynHooks hook;
    HirExpr *e;

    memset(d, 0, sizeof *d);
    d->kind = DK_LOCAL;
    d->name = intern(f->names, "x", 1);
    d->pos = f->at;

    memset(&log, 0, sizeof log);
    log.ret_omitted = u32;
    memset(&hook, 0, sizeof hook);
    hook.self = &log;
    hook.omitted = dyn_omitted;
    tc_set_dyn_hooks(tc, &hook);

    e = mk_path(f, d);
    CHECK(check_expr(tc, e, NULL) == u32);
    CHECK_EQ_INT(log.nomitted, 1);
    CHECK(log.def == d);
    CHECK(d->ty == u32);
    CHECK(e->ty == u32);

    tc_set_dyn_hooks(tc, NULL);
}

int main(void) {
    TyFix f;
    Tc *tc;

    tyfix_new(&f);
    tc = tc_new(NULL, f.tc, f.names, f.diags);

    test_param_use_method(&f, tc);
    test_param_use_index(&f, tc);
    test_param_use_index_set(&f, tc);
    test_param_use_for(&f, tc);
    test_param_oracle_for(&f, tc);
    test_dyn_method(&f, tc);
    test_dyn_index(&f, tc);
    test_dyn_omitted(&f, tc);

    tc_free(tc);
    tyfix_free(&f);
    TEST_MAIN_END()
}
