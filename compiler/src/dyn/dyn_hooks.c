#include "dyn.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "sir/intrin.h"
#include "sir/sirbuild.h"
#include "strbuf.h"
#include "syntax/ast.h"

/* The Dyn struct lives in std/dyn.sc, which is an imported module, so it is
   not necessarily among sema->units (the main unit's own items).  Scan the
   main units first, then every imported module. */
static const HirDef *find_dyn_def(const HirUnit *u, Sym s) {
    uint32_t j;

    if (!u)
        return NULL;
    for (j = 0; j < u->items.n; j++) {
        const HirDef *d = u->items.v[j];
        if (d && d->name == s && d->kind == DK_STRUCT)
            return d;
    }
    return NULL;
}

static const Type *find_dyn_type(Tc *tc) {
    uint32_t i;
    Sym s;
    const HirDef *d = NULL;

    if (!tc || !tc->sema || !tc->names)
        return NULL;
    s = intern(tc->names, "Dyn", 3);
    for (i = 0; i < tc->sema->nunits && !d; i++)
        d = find_dyn_def(tc->sema->units[i], s);
    for (i = 0; i < tc->sema->nmods && !d; i++) {
        struct Module *m = tc->sema->mods[i];
        if (m)
            d = find_dyn_def(m->unit, s);
    }
    if (d)
        return ty_adt(tc->tctx, d, NULL, 0, NULL, 0, NULL, 0);
    return ty_prim(tc->tctx, P_I64);
}

static bool is_dyn_type(Tc *tc, const Type *t) {
    const Type *p = ty_prune(t);
    const Type *dt = find_dyn_type(tc);

    if (!p || !dt)
        return false;
    if (p == dt)
        return true;
    /* A Dyn that passed through an annotation, a function result or an
       `or else` unwrap can be interned as a node distinct from the canonical
       one find_dyn_type synthesises; what matters is that both denote the same
       Dyn struct declaration (Dyn takes no type arguments). */
    return p->kind == TY_ADT && dt->kind == TY_ADT &&
           p->decl == dt->decl && p->n == dt->n;
}

static const Type *check_dyn_list(Tc *tc, HirExpr *e, const Expect *ex) {
    uint32_t i;
    const Type *dt;

    (void)ex;
    e->kind = HK_DYN_LIST;
    for (i = 0; i < e->list.n; i++)
        if (e->list.v[i])
            (void)check_expr(tc, e->list.v[i], NULL);
    dt = find_dyn_type(tc);
    e->ty = dt;
    return dt;
}

static const Type *check_dyn_map(Tc *tc, HirExpr *e, const Expect *ex) {
    uint32_t i;
    const Type *dt;

    (void)ex;
    e->kind = HK_DYN_MAP;
    for (i = 0; i < e->list.n; i++)
        if (e->list.v[i])
            (void)check_expr(tc, e->list.v[i], NULL);
    dt = find_dyn_type(tc);
    e->ty = dt;
    return dt;
}

static const Type *dyn_hook_binary(void *self, Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic)
        return NULL;
    if (!is_dyn_type(tc, l) && !is_dyn_type(tc, r))
        return NULL;
    if (e && (e->op == BIN_EQ || e->op == BIN_NE || e->op == BIN_LT ||
              e->op == BIN_LE || e->op == BIN_GT || e->op == BIN_GE ||
              e->op == BIN_LAND || e->op == BIN_LOR))
        return ty_prim(tc->tctx, P_BOOL);
    return find_dyn_type(tc);
}

static const Type *dyn_hook_unary(void *self, Tc *tc, HirExpr *e, const Type *x) {
    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, x))
        return NULL;
    if (e && e->op == UN_NOT)
        return ty_prim(tc->tctx, P_BOOL);
    return find_dyn_type(tc);
}

static const Type *dyn_hook_call(void *self, Tc *tc, HirExpr *e, const Type *callee) {
    (void)self; (void)e;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, callee))
        return NULL;
    return find_dyn_type(tc);
}

static const Type *dyn_hook_method(void *self, Tc *tc, HirExpr *e, const Type *recv, Sym name) {
    (void)self; (void)e; (void)name;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, recv))
        return NULL;
    return find_dyn_type(tc);
}

static const Type *dyn_hook_index(void *self, Tc *tc, HirExpr *e, const Type *base,
                                  const Type *key, int ctx) {
    (void)self; (void)e; (void)key; (void)ctx;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, base))
        return NULL;
    return find_dyn_type(tc);
}

static const Type *dyn_hook_field(void *self, Tc *tc, HirExpr *e, const Type *base, Sym name) {
    (void)self; (void)e; (void)name;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, base))
        return NULL;
    return find_dyn_type(tc);
}

static bool dyn_hook_coerce(void *self, Tc *tc, HirExpr **e, const Type *have, const Type *want) {
    (void)self; (void)e;
    if (!tc || !tc->unit || !tc->unit->dynamic)
        return false;
    return is_dyn_type(tc, have) || is_dyn_type(tc, want);
}

static const Type *dyn_hook_omitted(void *self, Tc *tc, const HirDef *d) {
    (void)self; (void)d;
    if (!tc || !tc->unit || !tc->unit->dynamic)
        return NULL;
    return find_dyn_type(tc);
}

static void bld_dyn_lit(Bld *b, const HirExpr *e, SirPlace *dst) {
    uint32_t i, nargs = 0;
    SirOperand *args = NULL;
    SirBlock next;
    SirTerm tm;
    SirPlace dest;
    IntrinId iid = (e->kind == HK_DYN_LIST) ? IN_DYN_LIST : IN_DYN_MAP;

    if (e->list.n > 0) {
        args = (SirOperand *)arena_alloc(b->a, (size_t)e->list.n * sizeof *args);
        for (i = 0; i < e->list.n; i++) {
            if (e->list.v[i])
                args[nargs++] = bld_operand(b, e->list.v[i]);
        }
    }
    dest = dst ? *dst : sir_place_local(b->body, bld_temp(b, e->ty, e));
    next = bld_new_block(b);
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_CALL;
    tm.org = bld_origin(b, e);
    tm.u.call.callee.kind = CL_INTRINSIC;
    tm.u.call.callee.intrinsic = (uint16_t)iid;
    tm.u.call.args = args;
    tm.u.call.nargs = nargs;
    tm.u.call.dest = dest;
    tm.u.call.target = next;
    bld_term(b, tm);
    bld_set_cur(b, next);
}

static void dump_dyn_ext(struct Sb *out_p, const HirExpr *e) {
    Sb *out = (Sb *)out_p;
    if (!out || !e)
        return;
    sb_puts(out, e->kind == HK_DYN_LIST ? "dyn.list" : "dyn.map");
}

static const DynHooks k_dyn_hooks = {
    NULL,
    dyn_hook_binary,
    dyn_hook_unary,
    dyn_hook_call,
    dyn_hook_method,
    dyn_hook_index,
    dyn_hook_field,
    dyn_hook_coerce,
    dyn_hook_omitted
};

static bool g_dyn_registered = false;

void dyn_register_all(void) {
    if (g_dyn_registered)
        return;
    g_dyn_registered = true;
    tc_register_other((uint32_t)NK_DYN_LIST, check_dyn_list);
    tc_register_other((uint32_t)NK_DYN_MAP,  check_dyn_map);
    tc_register_ext(HK_DYN_LIST, check_dyn_list);
    tc_register_ext(HK_DYN_MAP,  check_dyn_map);
    hir_dump_register_ext(HK_DYN_LIST, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_MAP,  dump_dyn_ext);
    bld_register_ext(HK_DYN_LIST, bld_dyn_lit);
    bld_register_ext(HK_DYN_MAP,  bld_dyn_lit);
    dyn_register_emit();
}

static void dyn_install(Sema *s) {
    Tc *tc;
    dyn_register_all();
    tc = s ? tc_for_sema(s) : NULL;
    if (tc)
        tc_set_dyn_hooks(tc, &k_dyn_hooks);
}

const SemaPlugin dyn_plugin = {
    "dyn",
    dyn_install
};
