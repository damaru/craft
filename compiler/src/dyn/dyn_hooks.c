#include "dyn.h"

#include <string.h>

#include "check/check.h"
#include "ct/value.h"
#include "sema/sema.h"
#include "sema/hir_core.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "sir/intrin.h"
#include "sir/sirbuild.h"
#include "strbuf.h"
#include "syntax/ast.h"

/* The Dyn struct lives in std/dyn.craft, which is an imported module, so it is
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

static const HirDef *find_dyn_decl(Tc *tc) {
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
    return d;
}

static const Type *find_dyn_type(Tc *tc) {
    const HirDef *d = find_dyn_decl(tc);

    if (d)
        return ty_adt(tc->tctx, d, NULL, 0, NULL, 0, NULL, 0);
    return ty_prim(tc->tctx, P_I64);
}

static bool is_dyn_type(Tc *tc, const Type *t) {
    const Type *p = ty_prune(t);
    const HirDef *d = find_dyn_decl(tc);
    const Type *dt;

    if (!p || !d)
        return false;
    dt = find_dyn_type(tc);
    if (!dt)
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

bool dyn_is_type(const struct TyCtx *tc, const Type *t) {
    const TyHost *h;
    const char *s;
    Sym nm;
    uint32_t f;

    t = ty_prune(t);
    if (!tc || !t || t->kind != TY_ADT || !t->decl)
        return false;
    h = tyctx_host(tc);
    if (!h || !h->name)
        return false;
    if (h->flags) {
        f = h->flags(h->self, t->decl, NULL);
        if (!(f & ADF_GC_CARRYING))
            return false;
    }
    nm = h->name(h->self, t->decl);
    s = tyctx_sym_str(tc, nm);
    return s && strcmp(s, "Dyn") == 0;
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

static bool dyn_bin_op_supported(uint32_t op, bool *out_bool) {
    switch (op) {
    case BIN_ADD: case BIN_SUB: case BIN_MUL: case BIN_DIV: case BIN_REM:
        *out_bool = false;
        return true;
    case BIN_EQ: case BIN_NE: case BIN_LT: case BIN_LE: case BIN_GT:
    case BIN_GE: case BIN_LAND: case BIN_LOR:
        *out_bool = true;
        return true;
    default:
        return false;
    }
}

static const Type *dyn_hook_binary(void *self, Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    bool is_bool = false;

    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic)
        return NULL;
    if (!is_dyn_type(tc, l) && !is_dyn_type(tc, r))
        return NULL;
    if (!e || !dyn_bin_op_supported(e->op, &is_bool))
        return NULL;
    if (e->kind == HX_BINARY)
        e->kind = HK_DYN_BIN;
    if (is_bool)
        return ty_prim(tc->tctx, P_BOOL);
    return find_dyn_type(tc);
}

static const Type *dyn_hook_unary(void *self, Tc *tc, HirExpr *e, const Type *x) {
    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, x))
        return NULL;
    if (!e || (e->op != UN_NOT && e->op != UN_NEG))
        return NULL;
    if (e->kind == HX_UNARY)
        e->kind = HK_DYN_UN;
    if (e->op == UN_NOT)
        return ty_prim(tc->tctx, P_BOOL);
    return find_dyn_type(tc);
}

static const Type *dyn_hook_call(void *self, Tc *tc, HirExpr *e, const Type *callee) {
    uint32_t i;

    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, callee))
        return NULL;
    if (e && e->kind == HX_CALL) {
        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i])
                (void)check_expr(tc, e->list.v[i], NULL);
        e->kind = HK_DYN_CALL;
    }
    return find_dyn_type(tc);
}

static const Type *dyn_hook_method(void *self, Tc *tc, HirExpr *e, const Type *recv, Sym name) {
    uint32_t i;

    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, recv))
        return NULL;
    if (e && e->kind == HX_CALL && e->a && e->a->kind == HX_MEMBER) {
        HirExpr *callee = e->a;
        HirExpr *receiver = callee->a;

        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i])
                (void)check_expr(tc, e->list.v[i], NULL);
        e->a = receiver;
        e->name = name;
        e->kind = HK_DYN_METHOD;
        return find_dyn_type(tc);
    }
    return find_dyn_type(tc);
}

static const Type *dyn_hook_index(void *self, Tc *tc, HirExpr *e, const Type *base,
                                  const Type *key, int ctx) {
    (void)self; (void)key; (void)ctx;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, base))
        return NULL;
    if (e && e->kind == HX_INDEX)
        e->kind = HK_DYN_INDEX;
    return find_dyn_type(tc);
}

static const Type *dyn_hook_field(void *self, Tc *tc, HirExpr *e, const Type *base, Sym name) {
    (void)self; (void)name;
    if (!tc || !tc->unit || !tc->unit->dynamic || !is_dyn_type(tc, base))
        return NULL;
    if (e && e->kind == HX_MEMBER)
        e->kind = HK_DYN_PROP;
    return find_dyn_type(tc);
}

static bool dyn_unbox_target(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_STR)
        return true;
    if (t->kind != TY_PRIM)
        return false;
    return ty_is_prim(t, P_BOOL) || ty_is_int(t) || ty_is_float(t);
}

static HirExpr *dyn_wrap_coerce(Tc *tc, HirExpr *inner, uint32_t kind,
                                const Type *ty) {
    HirExpr *copy;
    HirExpr *node;

    if (!tc || !tc->sema || !inner)
        return NULL;
    copy = (HirExpr *)arena_alloc(tc->sema->arena, sizeof *copy);
    if (!copy)
        return NULL;
    *copy = *inner;
    node = hexpr_new(tc->sema, (HirExprKind)kind, inner->pos);
    if (!node)
        return NULL;
    node->a = copy;
    node->ty = ty;
    return node;
}

static bool dyn_hook_coerce(void *self, Tc *tc, HirExpr **e, const Type *have, const Type *want) {
    bool hd, wd;

    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !e || !*e)
        return false;
    hd = is_dyn_type(tc, have);
    wd = is_dyn_type(tc, want);
    if (hd && wd)
        return true;
    if (wd && !hd)
    {
        HirExpr *node = dyn_wrap_coerce(tc, *e, HK_DYN_BOX, want);
        if (!node)
            return false;
        *e = node;
        return true;
    }
    if (hd && !wd && dyn_unbox_target(want))
    {
        HirExpr *node = dyn_wrap_coerce(tc, *e, HK_DYN_UNBOX, want);
        if (!node)
            return false;
        *e = node;
        return true;
    }
    return false;
}

static const Type *dyn_hook_omitted(void *self, Tc *tc, const HirDef *d) {
    (void)self; (void)d;
    if (!tc || !tc->unit || !tc->unit->dynamic)
        return NULL;
    return find_dyn_type(tc);
}

static HirExpr *dyn_hook_truthy(void *self, Tc *tc, HirExpr *cond) {
    HirExpr *copy;
    HirExpr *node;

    (void)self;
    if (!tc || !tc->unit || !tc->unit->dynamic || !cond ||
        !is_dyn_type(tc, cond->ty))
        return NULL;
    copy = (HirExpr *)arena_alloc(tc->sema->arena, sizeof *copy);
    if (!copy)
        return NULL;
    *copy = *cond;
    node = hexpr_new(tc->sema, (HirExprKind)HK_DYN_TRUTHY, cond->pos);
    if (!node)
        return NULL;
    node->a = copy;
    node->ty = ty_prim(tc->tctx, P_BOOL);
    return node;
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

static IntrinId dyn_bin_intrin(uint32_t op) {
    switch (op) {
    case BIN_ADD: return IN_DYN_ADD;
    case BIN_SUB: return IN_DYN_SUB;
    case BIN_MUL: return IN_DYN_MUL;
    case BIN_DIV: return IN_DYN_DIV;
    case BIN_REM: return IN_DYN_REM;
    case BIN_EQ:  return IN_DYN_EQ;
    case BIN_NE:  return IN_DYN_NE;
    case BIN_LT:  return IN_DYN_LT;
    case BIN_LE:  return IN_DYN_LE;
    case BIN_GT:  return IN_DYN_GT;
    case BIN_GE:  return IN_DYN_GE;
    case BIN_LAND: return IN_DYN_LAND;
    case BIN_LOR:  return IN_DYN_LOR;
    default: return IN_COUNT;
    }
}

static void bld_dyn_intrin(Bld *b, const HirExpr *at, IntrinId id,
                           const SirOperand *args, uint32_t nargs,
                           SirPlace *dst) {
    SirBlock next;
    SirTerm tm;
    SirPlace dest;
    SirOperand *acopy = NULL;

    if (!b || !at || id == IN_COUNT)
        return;
    if (nargs > 0 && args) {
        acopy = (SirOperand *)arena_alloc(b->a, (size_t)nargs * sizeof *acopy);
        memcpy(acopy, args, (size_t)nargs * sizeof *acopy);
    }
    dest = dst ? *dst : sir_place_local(b->body, bld_temp(b, at->ty, at));
    next = bld_new_block(b);
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_CALL;
    tm.org = bld_origin(b, at);
    tm.u.call.callee.kind = CL_INTRINSIC;
    tm.u.call.callee.intrinsic = (uint16_t)id;
    tm.u.call.args = acopy;
    tm.u.call.nargs = nargs;
    tm.u.call.dest = dest;
    tm.u.call.target = next;
    bld_term(b, tm);
    bld_set_cur(b, next);
}

static SirOperand dyn_name_const(Bld *b, Sym name, const HirExpr *at) {
    CtVal *cv = (CtVal *)arena_alloc(b->a, sizeof *cv);
    SirOperand op;
    const char *text = tyctx_sym_str(b->cx->tc, name);
    size_t n = text ? strlen(text) : 0;

    memset(cv, 0, sizeof *cv);
    cv->k = CV_STR;
    cv->as.s.p = text ? text : "";
    cv->as.s.n = n;
    memset(&op, 0, sizeof op);
    op.kind = SO_CONST;
    op.ty = ty_str(b->cx->tc, region_static(b->cx->tc));
    op.k = cv;
    (void)at;
    return op;
}

static void bld_dyn_bin(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand args[2];
    IntrinId id;

    if (!e || !e->a || !e->b)
        return;
    id = dyn_bin_intrin(e->op);
    if (id == IN_COUNT)
        return;
    args[0] = bld_operand(b, e->a);
    args[1] = bld_operand(b, e->b);
    bld_dyn_intrin(b, e, id, args, 2, dst);
}

static void bld_dyn_un(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand arg;

    if (!e || !e->a)
        return;
    arg = bld_operand(b, e->a);
    bld_dyn_intrin(b, e, e->op == UN_NOT ? IN_DYN_NOT : IN_DYN_NEG,
                   &arg, 1, dst);
}

static void bld_dyn_call(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand *args;
    uint32_t i, n;

    if (!e || !e->a)
        return;
    n = 1 + e->list.n;
    args = (SirOperand *)arena_alloc(b->a, (size_t)n * sizeof *args);
    args[0] = bld_operand(b, e->a);
    for (i = 0; i < e->list.n; i++)
        args[i + 1] = bld_operand(b, e->list.v[i]);
    bld_dyn_intrin(b, e, IN_DYN_CALL, args, n, dst);
}

static void bld_dyn_method(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand *args;
    uint32_t i, n;

    if (!e || !e->a)
        return;
    n = 2 + e->list.n;
    args = (SirOperand *)arena_alloc(b->a, (size_t)n * sizeof *args);
    args[0] = bld_operand(b, e->a);
    args[1] = dyn_name_const(b, e->name, e);
    for (i = 0; i < e->list.n; i++)
        args[i + 2] = bld_operand(b, e->list.v[i]);
    bld_dyn_intrin(b, e, IN_DYN_METHOD, args, n, dst);
}

static void bld_dyn_index(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand args[2];

    if (!e || !e->a || !e->b)
        return;
    args[0] = bld_operand(b, e->a);
    args[1] = bld_operand(b, e->b);
    bld_dyn_intrin(b, e, IN_DYN_INDEX_GET, args, 2, dst);
}

static void bld_dyn_prop(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand args[2];

    if (!e || !e->a)
        return;
    args[0] = bld_operand(b, e->a);
    args[1] = dyn_name_const(b, e->name, e);
    bld_dyn_intrin(b, e, IN_DYN_PROP, args, 2, dst);
}

static void bld_dyn_box(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand arg;

    if (!e || !e->a)
        return;
    arg = bld_operand(b, e->a);
    bld_dyn_intrin(b, e, IN_DYN_BOX, &arg, 1, dst);
}

static void bld_dyn_unbox(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand arg;

    if (!e || !e->a)
        return;
    arg = bld_operand(b, e->a);
    bld_dyn_intrin(b, e, IN_DYN_UNBOX, &arg, 1, dst);
}

static void bld_dyn_truthy(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand arg;

    if (!e || !e->a)
        return;
    arg = bld_operand(b, e->a);
    bld_dyn_intrin(b, e, IN_DYN_TRUTHY, &arg, 1, dst);
}

static void dump_dyn_ext(struct Sb *out_p, const HirExpr *e) {
    Sb *out = (Sb *)out_p;
    const char *nm = "dyn";

    if (!out || !e)
        return;
    switch (e->kind) {
    case HK_DYN_LIST: nm = "dyn.list"; break;
    case HK_DYN_MAP: nm = "dyn.map"; break;
    case HK_DYN_BIN: nm = "dyn.bin"; break;
    case HK_DYN_UN: nm = "dyn.un"; break;
    case HK_DYN_CALL: nm = "dyn.call"; break;
    case HK_DYN_METHOD: nm = "dyn.method"; break;
    case HK_DYN_INDEX: nm = "dyn.index"; break;
    case HK_DYN_PROP: nm = "dyn.prop"; break;
    case HK_DYN_BOX: nm = "dyn.box"; break;
    case HK_DYN_UNBOX: nm = "dyn.unbox"; break;
    case HK_DYN_TRUTHY: nm = "dyn.truthy"; break;
    default: break;
    }
    sb_puts(out, nm);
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
    dyn_hook_omitted,
    dyn_hook_truthy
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
    hir_dump_register_ext(HK_DYN_BIN,  dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_UN,   dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_CALL, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_METHOD, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_INDEX, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_PROP, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_BOX,  dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_UNBOX, dump_dyn_ext);
    hir_dump_register_ext(HK_DYN_TRUTHY, dump_dyn_ext);
    bld_register_ext(HK_DYN_LIST, bld_dyn_lit);
    bld_register_ext(HK_DYN_MAP,  bld_dyn_lit);
    bld_register_ext(HK_DYN_BIN,  bld_dyn_bin);
    bld_register_ext(HK_DYN_UN,   bld_dyn_un);
    bld_register_ext(HK_DYN_CALL, bld_dyn_call);
    bld_register_ext(HK_DYN_METHOD, bld_dyn_method);
    bld_register_ext(HK_DYN_INDEX, bld_dyn_index);
    bld_register_ext(HK_DYN_PROP, bld_dyn_prop);
    bld_register_ext(HK_DYN_BOX,  bld_dyn_box);
    bld_register_ext(HK_DYN_UNBOX, bld_dyn_unbox);
    bld_register_ext(HK_DYN_TRUTHY, bld_dyn_truthy);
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
