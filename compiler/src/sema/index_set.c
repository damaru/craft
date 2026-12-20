#include "sema/tc.h"

#include <string.h>
#include "sema/scope.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "syntax/ast.h"
#include "dyn/dyn.h"

/* M3d D07: `x[k] = e` and `x[k] op= e` (language.md §7.1, §6.7).

   The target is typed by D06's index_check with the assignment-target flag, so
   a built-in array element and a user IndexSet/IndexMut element are told
   apart there.  This file owns what index_check does not: the writability of
   the place, the coercion of the value, the compound operator over the
   element type, and the write rewrite of §7.1:

       x[k] = e        set(^x, k, e)          when T satisfies IndexSet
                       *get_mut(^x, k) = e    otherwise
       x[k] op= e      get_mut(^x, k) as the place, when T has IndexMut
                       { const kk = k; set(^x, kk, get(&x, kk) op e) }
                       when T has Index + IndexSet and the key must be
                       bound; a Copy literal or plain name is re-readable,
                       so it keeps the cheaper compound-place form

   A built-in element (`HK_INDEX_BI`) is already the place the value is
   written to, so it keeps the statement shape.  A user target is rewritten
   to the requirement form when the level-0 SatHost finds the satisfaction;
   when it cannot decide (a `TY_PARAM`, an inference variable, or a missing
   host) the node is left in place and only typed, as D06 does for reads. */

typedef enum WriteMode { WM_NONE, WM_SET, WM_MUT } WriteMode;

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static const Type *err_not_place(Tc *tc, Pos at) {
    return tc_err(tc, at, E_300, "cannot assign to this expression");
}

static const Type *err_immutable(Tc *tc, Pos at) {
    return tc_err(tc, at, E_003, "cannot assign to an immutable binding");
}

static const Type *err_shared(Tc *tc, Pos at, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    return tc_err(tc, at, E_003,
                  "cannot write through a shared reference of type '%s'", ts);
}

/* §11.4, the rule assign.c's base_ok applies to a plain place: a `gc(T)`
   handle is `Copy` and shared, checked mutation goes through a cell, and a
   direct write is the `unsafe` route.  An index or member write through a
   handle is the same write, so it is the same E400 outside `unsafe`
   (§12.4).  ISS-191. */
static const Type *err_gc_unsafe(Tc *tc, Pos at, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    return tc_err(tc, at, E_400,
                  "a write through a '%s' handle requires `unsafe`; checked "
                  "mutation of GC-managed data goes through a cell "
                  "(`Cell`/`RefCell`)", ts);
}

static const Type *err_const_ptr(Tc *tc, Pos at) {
    return tc_err(tc, at, E_003, "cannot write through a 'ptr(const(T))'");
}

static const Type *err_ptr_unsafe(Tc *tc, Pos at) {
    return tc_err(tc, at, E_400,
                  "a write through a raw pointer requires `unsafe`");
}

static const Type *no_compound(Tc *tc, Pos at, const Type *T, const Type *K) {
    char ts[192], ks[192];

    ty_str_buf(tc->tctx, T, ts, sizeof ts);
    ty_str_buf(tc->tctx, K, ks, sizeof ks);
    return tc_err(tc, at, E_505,
                  "type '%s' does not satisfy 'IndexMut' for key type '%s'",
                  ts, ks);
}

/* Whether a write may land in the base of the index target, following the
   same place rules as assign.c: the root binding must be `var`, or the base
   must be reached through a `mut` or `own` place, a non-const raw pointer
   (inside `unsafe`), or a `gc` handle (inside `unsafe`, §11.4). */
static bool base_write(Tc *tc, const HirExpr *base, Pos at);

static bool place_write(Tc *tc, const HirExpr *e, Pos at) {
    if (!e) {
        (void)err_not_place(tc, at);
        return false;
    }
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        if (e->def && (e->def->flags & DF_MUTABLE))
            return true;
        (void)err_immutable(tc, at);
        return false;
    case HX_MEMBER:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_FIELD_TUPLE:
        return base_write(tc, e->a, at);
    case HX_UNARY:
        if (e->op != UN_DEREF) {
            (void)err_not_place(tc, at);
            return false;
        }
        return base_write(tc, e->a, at);
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
        /* Same rule as assign.c: a write into an element needs a writable
           base, so follow the base rather than trusting the index node. */
        return base_write(tc, e->a, at);
    case HK_TEMP:
        return true;
    default:
        (void)err_not_place(tc, at);
        return false;
    }
}

static bool base_write(Tc *tc, const HirExpr *base, Pos at) {
    const Type *t = base ? ty_prune(base->ty) : NULL;

    if (!t) {
        (void)err_not_place(tc, at);
        return false;
    }
    switch (t->kind) {
    case TY_REF:
        (void)err_shared(tc, at, t);
        return false;
    case TY_PTR:
        if (t->elem && ty_prune(t->elem)->kind == TY_CONST) {
            (void)err_const_ptr(tc, at);
            return false;
        }
        /* A write through `p[i]` (ISS-216) lands in the pointee, not in the
           binding that holds the pointer, so it does not require `var p`;
           what it requires is `unsafe` (§12.3), reported here only if the
           index rule of index.c did not already do so. */
        if (!tc->in_unsafe) {
            (void)err_ptr_unsafe(tc, at);
            return false;
        }
        return true;
    case TY_OWN:
        return place_write(tc, base, at);
    case TY_MUT:
    case TY_SLICE_MUT:
    case TY_PARAM:
        return true;
    case TY_GC:
        /* Same rule as assign.c's base_ok: the pointee of a gc handle is
           shared and its direct mutation is the `unsafe` route (§11.4). */
        if (!tc->in_unsafe) {
            (void)err_gc_unsafe(tc, at, t);
            return false;
        }
        return true;
    default:
        return place_write(tc, base, at);
    }
}

static bool write_ok(Tc *tc, HirExpr *target) {
    if (tc_place_mutable(target))
        return true;
    if (!target || !target->a) {
        (void)err_not_place(tc, target ? target->pos : (Pos){ 0, 0 });
        return false;
    }
    return base_write(tc, target->a, target->pos);
}

static void type_value(Tc *tc, HirStmt *st, const Type *elem) {
    Expect sub;

    if (!st->init)
        return;
    sub.ty = elem;
    sub.cx = CX_VALUE;
    (void)check_expr(tc, st->init, elem ? &sub : NULL);
    if (elem && st->init->ty && !has_err(st->init->ty))
        (void)tc_coerce(tc, st->init, elem);
}

/* ---- requirement lookup ---- */

static bool query_index(Tc *tc, const void *req, const Type *T, const Type *K,
                        const Type **out_v) {
    const Type *args[3];
    const Type *const *out = NULL;
    const void *sat = NULL;

    if (!req || !tc->sat || !tc->sat->query)
        return false;
    args[0] = T;
    args[1] = K;
    args[2] = ty_var(tc->tctx, VK_GENERAL, (Pos){ 0, 0 }, false);
    if (tc->sat->query(tc->sat->self, tc->tctx, req, args, 3, &out, &sat) !=
        SAT_MATCH)
        return false;
    if (out_v)
        *out_v = ty_prune(out && out[2] ? out[2] : args[2]);
    return true;
}

/* The object type behind a `ref`, `mut`, `own` or `gc` base, as index.c does. */
static const Type *base_obj(const Type *base) {
    const Type *t = ty_prune(base);

    if (t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN ||
              t->kind == TY_GC))
        return ty_prune(t->elem);
    return t;
}

/* Assignment prefers IndexSet; compound assignment tries IndexMut first, as
   §7.1 requires. */
static WriteMode write_mode(Tc *tc, const Type *T, const Type *K,
                            bool compound) {
    const void *set = tc->wk ? tc->wk->req_index_set : NULL;
    const void *mut = tc->wk ? tc->wk->req_index_mut : NULL;

    if (compound) {
        if (query_index(tc, mut, T, K, NULL))
            return WM_MUT;
        if (query_index(tc, set, T, K, NULL))
            return WM_SET;
    } else {
        if (query_index(tc, set, T, K, NULL))
            return WM_SET;
        if (query_index(tc, mut, T, K, NULL))
            return WM_MUT;
    }
    return WM_NONE;
}

/* ---- write forms ---- */

static HirTy *tyarg_of(Tc *tc, const Type *t, Pos at) {
    HirTy *h = hty_new(tc->sema, HT_NAME, at);

    h->ty = t;
    return h;
}

static HirTys tyargs_of(Tc *tc, const Type *T, const Type *K, const Type *V,
                        Pos at) {
    HirTys ts;

    ts.v = arena_alloc(tc->sema->arena, 3 * sizeof *ts.v);
    ts.v[0] = tyarg_of(tc, T, at);
    ts.v[1] = tyarg_of(tc, K, at);
    ts.v[2] = tyarg_of(tc, V, at);
    ts.n = 3;
    return ts;
}

static HirExpr *borrow_of(Tc *tc, HirExpr *base, const Type *T, Pos at) {
    HirExpr *b = hir_mk_borrow(tc->sema, at, true, base, !tc_is_place(base),
                               BO_INDEX);

    b->ty = ty_mut(tc->tctx, region_elided(tc->tctx), T);
    return b;
}

static HirExpr *borrow_ref_of(Tc *tc, HirExpr *base, const Type *T, Pos at) {
    HirExpr *b = hir_mk_borrow(tc->sema, at, false, base, !tc_is_place(base),
                               BO_INDEX);

    b->ty = ty_ref(tc->tctx, region_elided(tc->tctx), T);
    return b;
}

static Sym op_sym(Tc *tc, const char *name) {
    return intern(tc->names, name, strlen(name));
}

/* `set(^x, k, v)`: the statement becomes an expression statement. */
static bool rewrite_set(Tc *tc, HirStmt *st, const Type *T, const Type *K,
                        const Type *V) {
    HirExpr *base = st->e->a, *key = st->e->b;
    HirExpr *call;
    HirExprs args;
    HirTys tyargs;

    if (!tc->wk || !tc->wk->req_index_set)
        return false;
    args.v = arena_alloc(tc->sema->arena, 3 * sizeof *args.v);
    args.v[0] = borrow_of(tc, base, T, st->pos);
    args.v[1] = key;
    args.v[2] = st->init;
    args.n = 3;
    tyargs = tyargs_of(tc, T, K, V, st->pos);
    call = hir_mk_reqcall(tc->sema, st->pos, tc->wk->req_index_set,
                          op_sym(tc, "set"), tyargs, args, 0);
    call->ty = void_ty(tc);
    st->e = call;
    st->init = NULL;
    st->kind = HS_EXPR;
    return true;
}

/* `*get_mut(^x, k)` as an assignable place. */
static HirExpr *get_mut_place(Tc *tc, HirStmt *st, const Type *T,
                              const Type *K, const Type *V) {
    HirExpr *base = st->e->a, *key = st->e->b;
    HirExpr *call, *place;
    HirExprs args;
    HirTys tyargs;
    HirCore *c;

    if (!tc->wk || !tc->wk->req_index_mut)
        return NULL;
    args.v = arena_alloc(tc->sema->arena, 2 * sizeof *args.v);
    args.v[0] = borrow_of(tc, base, T, st->pos);
    args.v[1] = key;
    args.n = 2;
    tyargs = tyargs_of(tc, T, K, V, st->pos);
    call = hir_mk_reqcall(tc->sema, st->pos, tc->wk->req_index_mut,
                          op_sym(tc, "get_mut"), tyargs, args, 0);
    call->ty = ty_mut(tc->tctx, region_elided(tc->tctx), V);

    place = hexpr_new(tc->sema, (HirExprKind)HK_DEREF_BI, st->pos);
    c = arena_alloc(tc->sema->arena, sizeof *c);
    memset(c, 0, sizeof *c);
    c->kind = HK_DEREF_BI;
    c->u.deref.kind = TY_MUT;
    place->a = call;
    place->ty = V;
    place->ext = c;
    return place;
}

/* `get(&x, k)`: the read half of a compound index assignment. */
static HirExpr *get_call(Tc *tc, HirExpr *base, const Type *T, const Type *K,
                         const Type *V, HirExpr *key, Pos at) {
    HirExprs args;
    HirTys tyargs;
    HirExpr *call;

    args.v = arena_alloc(tc->sema->arena, 2 * sizeof *args.v);
    args.v[0] = borrow_ref_of(tc, base, T, at);
    args.v[1] = key;
    args.n = 2;
    tyargs = tyargs_of(tc, T, K, V, at);
    call = hir_mk_reqcall(tc->sema, at, tc->wk->req_index,
                          op_sym(tc, "get"), tyargs, args, 0);
    call->ty = V;
    return call;
}

/* `set(^x, k, v)` with an explicit key and value. */
static HirExpr *set_call(Tc *tc, HirExpr *base, const Type *T, const Type *K,
                         const Type *V, HirExpr *key, HirExpr *value, Pos at) {
    HirExprs args;
    HirTys tyargs;
    HirExpr *call;

    args.v = arena_alloc(tc->sema->arena, 3 * sizeof *args.v);
    args.v[0] = borrow_of(tc, base, T, at);
    args.v[1] = key;
    args.v[2] = value;
    args.n = 3;
    tyargs = tyargs_of(tc, T, K, V, at);
    call = hir_mk_reqcall(tc->sema, at, tc->wk->req_index_set,
                          op_sym(tc, "set"), tyargs, args, 0);
    call->ty = void_ty(tc);
    return call;
}

/* A user index target: rewrite to the form of §7.1 when the host resolves the
   index type.  Nested targets and a `TY_PARAM` base are left in place. */
static void rewrite_user(Tc *tc, HirStmt *st, const Type *V) {
    HirExpr *idx = st->e;
    const Type *T, *K;

    if (!idx || idx->kind != HX_INDEX || !idx->a || !idx->b)
        return;
    T = base_obj(idx->a->ty);
    K = ty_prune(idx->b->ty);
    if (!T || has_err(T) || !K || has_err(K))
        return;

    switch (write_mode(tc, T, K, false)) {
    case WM_SET:
        (void)rewrite_set(tc, st, T, K, V);
        break;
    case WM_MUT: {
        HirExpr *place = get_mut_place(tc, st, T, K, V);

        if (place)
            st->e = place;
        break;
    }
    case WM_NONE:
        break;
    }
}

/* ---- the statement rows ---- */

const Type *index_assign(Tc *tc, HirStmt *st, const Expect *ex) {
    Expect sub;
    const Type *lt;

    (void)ex;
    if (!tc || !st)
        return NULL;
    if (!st->e || !st->init) {
        if (st->e)
            (void)check_expr(tc, st->e, NULL);
        if (st->init)
            (void)check_expr(tc, st->init, NULL);
        (void)tc_err(tc, st->pos, E_399,
                     "assignment without a target and a value");
        return void_ty(tc);
    }

    sub.ty = NULL;
    sub.cx = CX_EXCL;
    lt = ty_prune(index_check(tc, st->e, &sub, true));
    if (!lt || has_err(lt)) {
        (void)check_expr(tc, st->init, NULL);
        return void_ty(tc);
    }
    if (!write_ok(tc, st->e)) {
        (void)check_expr(tc, st->init, NULL);
        return void_ty(tc);
    }

    type_value(tc, st, lt);
    if (has_err(st->init->ty))
        return void_ty(tc);
    rewrite_user(tc, st, lt);
    return void_ty(tc);
}

static uint32_t bin_op(uint32_t op) {
    switch (op) {
    case AS_ADD: return BIN_ADD;
    case AS_SUB: return BIN_SUB;
    case AS_MUL: return BIN_MUL;
    case AS_DIV: return BIN_DIV;
    case AS_REM: return BIN_REM;
    case AS_AND: return BIN_BITAND;
    case AS_OR: return BIN_BITOR;
    case AS_XOR: return BIN_BITXOR;
    case AS_SHL: return BIN_SHL;
    case AS_SHR: return BIN_SHR;
    default: return 0;
    }
}

/* `p op= e` types `p op e` over the element type, without checking the place
   a second time. */
static const Type *compound_op(Tc *tc, HirStmt *st, const Type *lt) {
    HirExpr lhs, bin;
    uint32_t op = bin_op(st->op);

    if (!op) {
        (void)check_expr(tc, st->init, NULL);
        return tc_err(tc, st->pos, E_399,
                      "unexpected assignment operator %u", (unsigned)st->op);
    }
    if (has_err(lt)) {
        (void)check_expr(tc, st->init, NULL);
        return lt;
    }

    memset(&lhs, 0, sizeof lhs);
    memset(&bin, 0, sizeof bin);
    lhs.kind = HK_COERCE;
    lhs.pos = st->e->pos;
    lhs.ty = lt;
    bin.kind = HX_BINARY;
    bin.pos = st->pos;
    bin.op = op;
    bin.a = &lhs;
    bin.b = st->init;
    /* check_expr so the operation's F2_NEEDS_UNSAFE reaches the one gate
       (ISS-200), exactly as a standalone binary expression does. */
    return check_expr(tc, &bin, NULL);
}

static bool key_copy(Tc *tc, const Type *K) {
    if (K && K->kind == TY_VAR && K->var && K->var->vk == VK_INT)
        return true;
    return ty_is_copy(tc->tctx, K);
}

/* A Copy key that is a literal or a plain `const`/`var` name is safe to read
   twice: no side effect and no work beyond the read.  Every other key (a
   call, arithmetic, a field or index read) is bound once as `kk`, and a
   non-Copy key is always bound. */
static bool key_reusable(Tc *tc, const HirExpr *k, const Type *K) {
    if (!key_copy(tc, K) || !k)
        return false;
    switch (k->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return k->def && (k->def->kind == DK_CONST ||
                          k->def->kind == DK_VAR);
    case HX_INT:
    case HX_CHAR:
    case HX_BOOL:
        return true;
    default:
        return false;
    }
}

static HirDef *key_local(Tc *tc, Pos at, const Type *K) {
    char buf[32];
    HirDef *d;

    snprintf(buf, sizeof buf, "kk%u", (unsigned)at.off);
    d = hdef_new(tc->sema, DK_LOCAL, intern(tc->names, buf, strlen(buf)),
                 at, tc->unit);
    d->ty = K;
    d->flags |= DF_GENERATED;
    d->parent = tc->fn;
    d->hyg = tc->fn ? tc->fn->hyg : 0;
    return d;
}

static HirExpr *key_read(Tc *tc, HirDef *d, Pos at) {
    HirExpr *e = hir_mk_local_fresh(tc->sema, at, d, d->ty);

    e->flags2 = key_copy(tc, d->ty) ? F2_USE_COPY : F2_USE_MOVE;
    return e;
}

/* `{ const kk = k; set(^x, kk, get(&x, kk) op e) }`.  The statement is
   replaced by a block so the key expression occurs exactly once. */
static void desugar_set_compound(Tc *tc, HirStmt *st, const Type *T,
                                 const Type *K, const Type *V) {
    HirExpr *idx = st->e, *base = idx->a, *key = idx->b;
    HirDef *kk = key_local(tc, idx->pos, K);
    HirPat *pat = arena_alloc(tc->sema->arena, sizeof *pat);
    HirStmt *let = arena_alloc(tc->sema->arena, sizeof *let);
    HirStmt *exp = arena_alloc(tc->sema->arena, sizeof *exp);
    HirBlock *blk = arena_alloc(tc->sema->arena, sizeof *blk);
    HirExpr *bin = hexpr_new(tc->sema, HX_BINARY, st->pos);
    Pos at = idx->pos;

    memset(pat, 0, sizeof *pat);
    pat->kind = HP_BIND;
    pat->pos = at;
    pat->ty = K;
    pat->def = kk;

    bin->op = bin_op(st->op);
    bin->a = get_call(tc, base, T, K, V, key_read(tc, kk, at), st->pos);
    bin->b = st->init;
    (void)check_expr(tc, bin, NULL);

    memset(let, 0, sizeof *let);
    let->kind = HS_LET;
    let->pos = at;
    let->pat = pat;
    let->def = kk;
    let->init = key;

    memset(exp, 0, sizeof *exp);
    exp->kind = HS_EXPR;
    exp->pos = st->pos;
    exp->e = set_call(tc, base, T, K, V, key_read(tc, kk, at), bin, st->pos);

    memset(blk, 0, sizeof *blk);
    blk->scope = scope_new(tc->sema, NULL, 3);
    blk->scope->unit = tc->unit;
    scope_declare(blk->scope, kk);
    blk->stmts.v = arena_alloc(tc->sema->arena, 2 * sizeof *blk->stmts.v);
    blk->stmts.v[0] = let;
    blk->stmts.v[1] = exp;
    blk->stmts.n = 2;
    blk->pos = at;

    memset(st, 0, sizeof *st);
    st->kind = HS_BLOCK;
    st->pos = at;
    st->then = blk;
}

const Type *index_compound(Tc *tc, HirStmt *st, const Expect *ex) {
    Expect sub;
    const Type *lt;

    (void)ex;
    if (!tc || !st)
        return NULL;
    if (!st->e || !st->init) {
        if (st->e)
            (void)check_expr(tc, st->e, NULL);
        if (st->init)
            (void)check_expr(tc, st->init, NULL);
        (void)tc_err(tc, st->pos, E_399,
                     "compound assignment without a target and a value");
        return void_ty(tc);
    }

    sub.ty = NULL;
    sub.cx = CX_EXCL;
    lt = ty_prune(index_check(tc, st->e, &sub, true));
    if (!lt || has_err(lt)) {
        (void)check_expr(tc, st->init, NULL);
        return void_ty(tc);
    }
    if (!write_ok(tc, st->e)) {
        (void)check_expr(tc, st->init, NULL);
        return void_ty(tc);
    }

    if (st->e->kind == HX_INDEX && st->e->a && st->e->b) {
        const Type *T = base_obj(st->e->a->ty);
        const Type *K = ty_prune(st->e->b->ty);

        if (T && !has_err(T) && K && !has_err(K)) {
            WriteMode mode = write_mode(tc, T, K, true);

            if (mode == WM_MUT) {
                HirExpr *place = get_mut_place(tc, st, T, K, lt);

                if (place)
                    st->e = place;
            } else if (mode == WM_SET) {
                if (!query_index(tc, tc->wk ? tc->wk->req_index : NULL,
                                 T, K, NULL)) {
                    (void)check_expr(tc, st->init, NULL);
                    (void)no_compound(tc, st->pos, T, K);
                    return void_ty(tc);
                }
                if (!key_reusable(tc, st->e->b, K)) {
                    desugar_set_compound(tc, st, T, K, lt);
                    return void_ty(tc);
                }
            }
        }
    }

    (void)compound_op(tc, st, lt);
    return void_ty(tc);
}
