#include "sema/tc.h"
#include "dyn/dyn.h"
#include "sema/tc_chain.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/sugar.h"

#include "syntax/ast.h"

/* typeck D09: comparisons (language.md §4.8, §7.1; Q140; decision).

   Primitive comparisons stay inline: equality on integers, floats, `bool`,
   `char`, `ptr(T)`, capture-free function pointers and plain enums, and
   ordering on integers, floats, `char` and `ptr(T)` (pointer ordering is
   flagged for the borrow checker's unsafe check). `bool` has no ordering: `<` and
   friends are E505 even though the Q140 rewrite would otherwise build a
   `PartialOrd` call, because no `PartialOrd(bool)` exists.

   Everything else is the borrowed-operand requirement call of Q140:
   `a == b` is `PartialEq.equals(&a, &b)`, `!=` negates it, `a < b` is
   `PartialOrd.lt(&a, &b)`, `<=` is `le`, and `>`/`>=` swap the argument
   order and set RQ_SWAP. Both operands are evaluated first, left to right,
   then borrowed; a non-place operand becomes an HK_TEMP of statement scope
   (Q140(3), §7.5) and a `ref`/`mut` operand compares through to its pointee
   (Q140(2)). The result type is always `bool`.

   Satisfaction checking is not D09's: the level-0 host (D13) and the generics stage's tables
   answer it, so when a real host is installed an unsatisfied concrete type is
   E505 here, while the builtin host (which knows only Copy/Zeroable/Integer)
   leaves the call for generics/lower to resolve. This keeps the D09 worktree, whose
   host is the builtin one, able to lower user `satisfy` items. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const char *bin_name(uint32_t op) {
    switch (op) {
    case BIN_LT: return "<";
    case BIN_LE: return "<=";
    case BIN_GT: return ">";
    case BIN_GE: return ">=";
    case BIN_EQ: return "==";
    case BIN_NE: return "!=";
    default: return "?";
    }
}

static bool is_eq_op(uint32_t op) {
    return op == BIN_EQ || op == BIN_NE;
}

static bool swapped(uint32_t op) {
    return op == BIN_GT || op == BIN_GE;
}

/* ---- primitive applicability (language.md §4.8) ---- */

static bool plain_enum(Tc *tc, const Type *t) {
    const TyHost *h;
    const HirDef *d;
    uint32_t nv, v;

    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    d = t->decl;
    if (d->kind != DK_ENUM)
        return false;
    h = tyctx_host(tc->tctx);
    if (!h || !h->variant_nfields || !h->nvariants)
        return true;
    nv = h->nvariants(h->self, t->decl);
    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

static bool eq_inline(Tc *tc, const Type *t) {
    const Type *u = ty_prune(t);

    if (!u)
        return false;
    if (ty_is_numeric(u) || (t->kind == TY_VAR && t->var &&
                             (t->var->vk == VK_INT || t->var->vk == VK_FLOAT)))
        return true;
    switch (u->kind) {
    case TY_PTR:
    case TY_FN:
        return true;
    case TY_PRIM:
        return u->prim == P_BOOL || u->prim == P_CHAR;
    case TY_ADT:
        return plain_enum(tc, u);
    default:
        return false;
    }
}

static bool ord_inline(const Type *t) {
    const Type *u = ty_prune(t);

    if (!u)
        return false;
    if (ty_is_numeric(u) || (t->kind == TY_VAR && t->var &&
                             (t->var->vk == VK_INT || t->var->vk == VK_FLOAT)))
        return true;
    if (u->kind == TY_PRIM && u->prim == P_CHAR)
        return true;
    return u->kind == TY_PTR;
}

static bool is_bool(const Type *t) {
    const Type *u = ty_prune(t);

    return u && u->kind == TY_PRIM && u->prim == P_BOOL;
}

/* ---- shared helpers ---- */

static const Region *elided(Tc *tc) {
    return region_elided(tc->tctx);
}

static bool is_method_value(const HirExpr *e) {
    return e && e->def && e->def->kind == DK_METHOD;
}

static bool is_place(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def && (e->def->kind == DK_VAR || e->def->kind == DK_CONST);
    case HX_MEMBER:
        return !is_method_value(e);
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
    case HK_FIELD_TUPLE:
    case HK_TEMP:
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

/* The type an operand is compared at: a `ref`/`mut` compares through to its
   pointee (Q140(2)); every other type, including `ptr(T)`, is itself. */
static const Type *cmp_type(const HirExpr *e) {
    const Type *t = e && e->ty ? ty_prune(e->ty) : NULL;

    if (t && (t->kind == TY_REF || t->kind == TY_MUT))
        return ty_prune(t->elem);
    return t;
}

static HirCore *core_new(Tc *tc, HirExpr *e, uint32_t kind) {
    HirCore *c = arena_alloc(tc->sema->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = kind;
    e->ext = c;
    return c;
}

static HirExpr *mk_temp(Tc *tc, HirExpr *owner, const Type *ty, Pos at) {
    HirExpr *e = hexpr_new(tc->sema, (HirExprKind)HK_TEMP, at);
    HirCore *c = core_new(tc, e, HK_TEMP);

    c->u.temp.scope = TMP_STMT;
    e->a = owner;
    e->ty = ty;
    return e;
}

static HirExpr *mk_borrow(Tc *tc, HirExpr *place, const Type *pointee, bool temp,
                          Pos at) {
    HirExpr *e = hir_mk_borrow(tc->sema, at, false, place, temp,
                               BO_ARG_REBORROW);

    e->ty = ty_ref(tc->tctx, elided(tc), pointee);
    return e;
}

static HirExpr *mk_deref(Tc *tc, HirExpr *operand, const Type *pointee,
                         TyKind kind, Pos at) {
    HirExpr *e = hexpr_new(tc->sema, (HirExprKind)HK_DEREF_BI, at);
    HirCore *c = core_new(tc, e, HK_DEREF_BI);

    c->u.deref.kind = kind;
    e->a = operand;
    e->ty = pointee;
    return e;
}

/* One borrowed argument of type `ref(_, pointee)`. A `ref` value is already
   that borrow; a `mut` is reborrowed shared through its pointee (deref, then
   borrow); a place is borrowed directly; anything else becomes a temporary
   first (Q140(3)). */
static HirExpr *cmp_arg(Tc *tc, HirExpr *operand, const Type *pointee, Pos at) {
    const Type *pt = ty_prune(operand->ty);

    if (pt && pt->kind == TY_REF)
        return operand;
    if (pt && pt->kind == TY_MUT) {
        HirExpr *base = is_place(operand) ? operand
                                          : mk_temp(tc, operand, pt, at);
        HirExpr *d = mk_deref(tc, base, pointee, TY_MUT, at);

        return mk_borrow(tc, d, pointee, false, at);
    }
    if (is_place(operand))
        return mk_borrow(tc, operand, pointee, false, at);
    return mk_borrow(tc, mk_temp(tc, operand, pointee, at), pointee, true, at);
}

static Sym sym(Tc *tc, const char *s) {
    return intern(tc->names, s, strlen(s));
}

static HirTys one_tyarg(Tc *tc, const Type *t, Pos at) {
    HirTy *h = hty_new(tc->sema, HT_NAME, at);
    HirTys ts;

    h->ty = t;
    ts.v = arena_alloc(tc->sema->arena, sizeof *ts.v);
    ts.v[0] = h;
    ts.n = 1;
    return ts;
}

/* The prelude requirement decl; the prelude is always loaded when a body is
   checked, so a NULL result is an internal gap rather than user error. */
static const void *req_for(Tc *tc, bool eq) {
    const void *r = NULL;
    HirDef *d;

    if (tc->wk)
        r = eq ? tc->wk->req_partial_eq : tc->wk->req_partial_ord;
    if (r)
        return r;
    d = wk_get(tc->sema, eq ? WK_PARTIALEQ : WK_PARTIALORD);
    if (!d || d->kind == DK_NONE)
        return NULL;
    return d;
}

/* A definitive "no satisfaction" is E505 when a real host is installed. The
   builtin host answers only Copy/Zeroable/Integer, so its NOMATCH here would
   be a false negative and the call is left to generics/lower. */
static bool sat_missing(Tc *tc, const void *req, const Type *t) {
    const Type *args[1];
    const Type *const *out = NULL;
    const void *sat = NULL;
    SatResult r;

    if (!req || !t || !tc->sat || !tc->sat->query ||
        tc->sat == &sat_builtin_host)
        return false;
    args[0] = t;
    r = tc->sat->query(tc->sat->self, tc->tctx, req, args, 1, &out, &sat);
    return r == SAT_NOMATCH || r == SAT_WHERE_FAILED;
}

/* The mismatch was already reported by tc_unify; mark the node as an error
   without emitting a second diagnostic. */
static const Type *bad_untyped_dupe(Tc *tc, HirExpr *e) {
    (void)tc;
    return e->ty = ty_err(tc->tctx);
}

static const Type *bad_mismatch(Tc *tc, HirExpr *e, const Type *l,
                                const Type *r) {
    char ls[192], rs[192];

    ty_str_buf(tc->tctx, ty_prune(l), ls, sizeof ls);
    ty_str_buf(tc->tctx, ty_prune(r), rs, sizeof rs);
    return e->ty = tc_err(tc, e->pos, E_300,
                          "operands of '%s' have different types: '%s' and '%s'",
                          bin_name(e->op), ls, rs);
}

static const Type *bad_untyped(Tc *tc, HirExpr *e) {
    return e->ty = tc_err(tc, e->pos, E_399,
                          "comparison operand without a type");
}

static const Type *bad_bool_order(Tc *tc, HirExpr *e) {
    return e->ty = tc_err(tc, e->pos, E_505,
                          "'bool' has no ordering (R3-5): no PartialOrd(bool) exists");
}

static const Type *bad_missing(Tc *tc, HirExpr *e, const char *req,
                               const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    return e->ty = tc_err(tc, e->pos, E_505,
                          "'%s' is not defined for '%s': no satisfaction of %s",
                          bin_name(e->op), ts, req);
}

/* ---- the Q140 rewrite ---- */

static const Type *req_compare(Tc *tc, HirExpr *e, const Type *t) {
    bool eq = is_eq_op(e->op);
    const void *req = req_for(tc, eq);
    const char *reqname = eq ? "PartialEq" : "PartialOrd";
    const char *opname;
    uint32_t flags = 0;
    HirExpr *a, *b, *call;
    HirExprs args;
    Pos pos = e->pos;
    uint32_t f2 = e->flags2, hyg = e->hyg;
    const Node *ast = e->ast;

    if (!req)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "internal error: missing prelude requirement '%s'",
                              reqname);
    if (sat_missing(tc, req, t))
        return bad_missing(tc, e, reqname, t);

    if (eq)
        opname = "equals";
    else if (e->op == BIN_LT || e->op == BIN_GT)
        opname = "lt";
    else
        opname = "le";

    a = cmp_arg(tc, e->a, t, pos);
    b = cmp_arg(tc, e->b, t, pos);
    args.v = arena_alloc(tc->sema->arena, 2 * sizeof *args.v);
    args.n = 2;
    if (swapped(e->op)) {
        args.v[0] = b;
        args.v[1] = a;
        flags |= RQ_SWAP | RQ_ORDER_AB;
    } else {
        args.v[0] = a;
        args.v[1] = b;
    }

    /* Requirement 46: a comparison the user wrote is marked so borrowck can decide
       the two-phase loan for an overloaded operator. */
    call = hir_mk_reqcall(tc->sema, pos, req, sym(tc, opname),
                          one_tyarg(tc, t, pos), args, flags | RQ_USER_WRITTEN);
    call->ty = ty_prim(tc->tctx, P_BOOL);

    /* `!=` is `equals(&a, &b)` carrying RQ_NEGATE: the flag records the source
       operator and is the single negation borrowck applies. No enclosing `!`, so
       the negation cannot be applied twice. */
    if (e->op == BIN_NE)
        hir_core_mut(call)->u.reqcall.flags |= RQ_NEGATE;
    *e = *call;
    e->flags2 = f2;
    e->hyg = hyg;
    e->ast = ast;
    e->pos = pos;
    return e->ty;
}

const Type *check_compare(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *l, *r, *lc, *rc, *u;
    bool same;

    (void)ex;
    if (!tc || !e)
        return NULL;
    if (!e->a || !e->b)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "comparison without both operands");

    /* check_binary has already typed the operands (it owns literal
       adoption); type them here only when this is called on its own. */
    if (!e->a->ty)
        (void)check_expr(tc, e->a, NULL);
    if (!e->b->ty)
        (void)check_expr(tc, e->b, NULL);
    l = e->a->ty;
    r = e->b->ty;
    if (!l || !r)
        return bad_untyped(tc, e);
    if (has_err(l) || has_err(r))
        return e->ty = ty_err(tc->tctx);

    lc = cmp_type(e->a);
    rc = cmp_type(e->b);
    if (!lc || !rc)
        return bad_untyped(tc, e);
    if (tc->infer)
        same = tc_unify(tc, lc, rc,
                        (InferOrigin){ e->pos, bin_name(e->op) });
    else
        same = lc->shape == rc->shape;
    if (!same) {
        /* tc_unify has already reported the mismatch at this position; a
           second diagnostic for the same operands is noise. Only report here
           when there is no Infer (a type-level context), where nothing else
           has said anything. */
        if (tc->infer)
            return bad_untyped_dupe(tc, e);
        return bad_mismatch(tc, e, lc, rc);
    }
    u = ty_prune(lc);

    if (is_eq_op(e->op)) {
        if (eq_inline(tc, lc))
            return e->ty = ty_prim(tc->tctx, P_BOOL);
        return req_compare(tc, e, u);
    }

    if (ord_inline(lc)) {
        if (u && u->kind == TY_PTR)
            e->flags2 |= (uint32_t)F2_NEEDS_UNSAFE;
        return e->ty = ty_prim(tc->tctx, P_BOOL);
    }
    if (is_bool(lc))
        return bad_bool_order(tc, e);
    return req_compare(tc, e, u);
}

/* The prelude requirement declaration of one arithmetic operator requirement
   (Add, Sub, Mul, Div, Rem). WellKnown covers comparisons, indexing, Deref
   and the iterators; the arithmetic ones are looked up by name, the same
   table genh_prelude_decl reads. */
static const void *req_named(Tc *tc, const char *name) {
    HirDef *d;

    if (!tc || !tc->sema || !tc->names)
        return NULL;
    d = scope_member(prelude_scope(tc->sema), sym(tc, name));
    return d && d->kind == DK_REQ ? d : NULL;
}

const Type *req_binop_call(Tc *tc, HirExpr *e, const Type *t) {
    const char *reqname, *opname;
    const void *req;
    HirExpr *a, *b, *call;
    HirExprs args;
    Pos pos = e->pos;
    uint32_t f2 = e->flags2, hyg = e->hyg;
    const Node *ast = e->ast;

    switch (e->op) {
    case BIN_ADD: reqname = "Add"; opname = "add"; break;
    case BIN_SUB: reqname = "Sub"; opname = "sub"; break;
    case BIN_MUL: reqname = "Mul"; opname = "mul"; break;
    case BIN_DIV: reqname = "Div"; opname = "div"; break;
    case BIN_REM: reqname = "Rem"; opname = "rem"; break;
    default: return NULL;
    }
    if (t && (t->flags & TF_HAS_ERR))
        return NULL;
    req = req_named(tc, reqname);
    if (!req)
        return NULL;
    /* The same borrowed-operand shape comparisons use (Q140): the operations
       take `ref(T)`, so a non-place operand becomes a temporary first. */
    a = cmp_arg(tc, e->a, t, pos);
    b = cmp_arg(tc, e->b, t, pos);
    args.v = arena_alloc(tc->sema->arena, 2 * sizeof *args.v);
    args.n = 2;
    args.v[0] = a;
    args.v[1] = b;
    call = hir_mk_reqcall(tc->sema, pos, req, sym(tc, opname),
                          one_tyarg(tc, t, pos), args, RQ_USER_WRITTEN);
    call->ty = t;
    *e = *call;
    e->flags2 = f2;
    e->hyg = hyg;
    e->ast = ast;
    e->pos = pos;
    return e->ty;
}

const Type *req_binop_rewrite(Tc *tc, HirExpr *e, const void *req,
                              const char *opname, const Type *t,
                              const Type *result, uint32_t flags, bool negate) {
    HirExpr *a, *b, *call;
    HirExprs args;
    Pos pos = e ? e->pos : (Pos){ 0, 0 };
    uint32_t f2 = e ? e->flags2 : 0, hyg = e ? e->hyg : 0;
    const Node *ast = e ? e->ast : NULL;

    if (!tc || !tc->sema || !e || !req || !opname || !t)
        return e ? (e->ty = ty_err(tc ? tc->tctx : NULL)) : NULL;
    a = cmp_arg(tc, e->a, t, pos);
    b = cmp_arg(tc, e->b, t, pos);
    args.v = arena_alloc(tc->sema->arena, 2 * sizeof *args.v);
    args.n = 2;
    args.v[0] = (flags & RQ_SWAP) ? b : a;
    args.v[1] = (flags & RQ_SWAP) ? a : b;
    call = hir_mk_reqcall(tc->sema, pos, req, sym(tc, opname),
                          one_tyarg(tc, t, pos), args, flags | RQ_USER_WRITTEN);
    if (negate)
        hir_core_mut(call)->u.reqcall.flags |= RQ_NEGATE;
    call->ty = result ? result : t;
    *e = *call;
    e->flags2 = f2;
    e->hyg = hyg;
    e->ast = ast;
    e->pos = pos;
    return e->ty;
}
