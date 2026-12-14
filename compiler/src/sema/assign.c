#include "sema/tc.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sugar.h"
#include "syntax/ast.h"

/* M3b B25: `p = e` and `p op= e` for non-index places (language.md §7.1,
   §7.4, §7.2).  The target is typed in exclusive-place context, the value
   against the place type, and a compound form goes through the same binary
   operator rule as the desugaring `p = p op e`.  A write through a shared
   `ref` and a write through `ptr(const(T))` are E003 (Q120); an index target
   is left to M3d's index rows.  Other write-through-shared cases are M5. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

static bool index_place(const HirExpr *e) {
    return e && (e->kind == HX_INDEX || e->kind == HK_INDEX_BI);
}

static bool is_place(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
    case HX_MEMBER:
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
    case HK_TEMP:
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

static bool err_not_place(Tc *tc, Pos at) {
    (void)tc_err(tc, at, E_300, "cannot assign to this expression");
    return false;
}

static bool err_immutable(Tc *tc, Pos at) {
    (void)tc_err(tc, at, E_003, "cannot assign to an immutable binding");
    return false;
}

static bool err_shared(Tc *tc, Pos at, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    (void)tc_err(tc, at, E_003,
                 "cannot write through a shared reference of type '%s'", ts);
    return false;
}

static bool err_const_ptr(Tc *tc, Pos at) {
    (void)tc_err(tc, at, E_003, "cannot write through a 'ptr(const(T))'");
    return false;
}

static bool err_ptr_unsafe(Tc *tc, Pos at) {
    (void)tc_err(tc, at, E_400,
                 "a write through a raw pointer requires `unsafe`");
    return false;
}

static bool place_ok(Tc *tc, const HirExpr *e, Pos at);

/* A field or deref of a base: auto-dereference decides whether the write
   lands in a shared borrow, a const raw pointee, or a mutable place. */
static bool base_ok(Tc *tc, const HirExpr *base, Pos at) {
    const Type *t = base ? ty_prune(base->ty) : NULL;

    if (!t)
        return err_not_place(tc, at);
    switch (t->kind) {
    case TY_REF:
        return err_shared(tc, at, t);
    case TY_PTR:
        if (t->elem && ty_prune(t->elem)->kind == TY_CONST)
            return err_const_ptr(tc, at);
        /* The write lands in the pointee, not in the binding that holds the
           pointer: `*p = e` does not require `p` itself to be mutable, so
           this is not E003.  What it does require is `unsafe` (§12.3: writes
           through a raw pointer), E400 outside one (§12.4), exactly as a
           field access through a raw pointer does. */
        if (!tc->in_unsafe)
            return err_ptr_unsafe(tc, at);
        return true;
    case TY_OWN:
        return place_ok(tc, base, at);
    case TY_MUT:
    case TY_GC:
    case TY_PARAM:
        return true;
    default:
        return place_ok(tc, base, at);
    }
}

static bool place_ok(Tc *tc, const HirExpr *e, Pos at) {
    if (!e)
        return err_not_place(tc, at);
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        if (!e->def || e->def->kind == DK_CONST)
            return err_immutable(tc, at);
        if (!(e->def->flags & DF_MUTABLE))
            return err_immutable(tc, at);
        return true;
    case HX_MEMBER:
        if (e->def && e->def->kind == DK_METHOD)
            return err_not_place(tc, at);
        return base_ok(tc, e->a, at);
    case HX_DEREF:
    case HK_DEREF_BI:
        return base_ok(tc, e->a, at);
    case HX_UNARY:
        return e->op == UN_DEREF ? base_ok(tc, e->a, at)
                                 : err_not_place(tc, at);
    case HK_FIELD_TUPLE:
        return base_ok(tc, e->a, at);
    case HX_INDEX:
    case HK_INDEX_BI:
        /* An index place is writable only when its base is: recurse through
           the same predicate instead of assuming every nested index is a
           mutable place (which accepted writes through a shared base). */
        return base_ok(tc, e->a, at);
    case HK_TEMP:
        return true;
    default:
        return err_not_place(tc, at);
    }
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

/* `p op= e` is `p = p op e`: type the operator against the already typed
   place without checking the place a second time. */
static const Type *check_compound(Tc *tc, HirStmt *st, const Type *lt) {
    HirExpr lhs = { 0 };
    HirExpr bin = { 0 };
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

    lhs.kind = HK_COERCE;
    lhs.pos = st->e->pos;
    lhs.ty = lt;
    bin.kind = HX_BINARY;
    bin.pos = st->pos;
    bin.op = op;
    bin.a = &lhs;
    bin.b = st->init;
    return check_binary(tc, &bin, NULL);
}

/* Index places are D06's index_check with the assignment-target flag; D07's
   index rows own the writability check, the value coercion, the compound
   operator over the element type and the write rewrite of §7.1. */

const Type *check_assign(Tc *tc, HirStmt *st, const Expect *ex) {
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

    if (index_place(st->e)) {
        if (st->op == AS_SET)
            (void)index_assign(tc, st, NULL);
        else
            (void)index_compound(tc, st, NULL);
        return void_ty(tc);
    }

    sub.ty = NULL;
    sub.cx = CX_EXCL;
    lt = ty_prune(check_expr(tc, st->e, &sub));
    if (lt && !has_err(lt))
        (void)place_ok(tc, st->e, st->e->pos);
    else if (!is_place(st->e))
        (void)err_not_place(tc, st->e->pos);

    if (st->op != AS_SET) {
        (void)check_compound(tc, st, lt);
        return void_ty(tc);
    }

    sub.ty = (lt && !has_err(lt)) ? lt : NULL;
    sub.cx = CX_VALUE;
    (void)check_expr(tc, st->init, sub.ty ? &sub : NULL);
    if (sub.ty && st->init->ty && !has_err(st->init->ty))
        (void)tc_coerce(tc, st->init, sub.ty);
    return void_ty(tc);
}
