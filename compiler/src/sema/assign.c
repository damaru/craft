#include "sema/tc.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sugar.h"
#include "syntax/ast.h"
#include "dyn/dyn.h"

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

/* §9.1: a parameter is immutable unless marked `var`, and §6.1 makes a
   `const` binding immutable.  The write may reach the binding through a
   field or an element projection (`s.x = 1`), and the subject of the error
   is the binding that is not mutable — naming the projected field instead
   (as resolving `s.x` to the field declaration once did) sent the reader to
   the struct declaration (ISS-191 row 3).  Name the root binding and say
   what makes it immutable. */
static bool err_immutable(Tc *tc, Pos at, const HirDef *d) {
    const char *hint, *name;

    if (!d || !d->name) {
        (void)tc_err(tc, at, E_003, "cannot assign to an immutable binding");
        return false;
    }
    if (d->kind == DK_PARAM)
        hint = "a parameter is immutable unless it is declared `var`";
    else if (d->kind == DK_CONST)
        hint = "a `const` is immutable";
    else
        hint = "the binding is not declared `var`";
    name = tyctx_sym_str(tc->tctx, d->name);
    (void)tc_err(tc, at, E_003, "cannot assign to or through '%s': %s", name,
                 hint);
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

/* §11.4: a `gc(T)` handle is `Copy` and handles alias at run time, so safe
   code may form only shared borrows of it, and "checked mutation of
   GC-managed data goes through a cell ... or through `unsafe`".  A direct
   write to the pointee is therefore the unchecked route: not a binding
   question (`var g: gc(T)` changes nothing, because the binding is never
   assigned and the handle is shared), and not a deep-`const` question
   either; it is an unsafe operation outside `unsafe`, which §12.4 makes
   E400, exactly as a write through a raw pointer is.  A cell is the checked
   spelling.  ISS-191 row 1. */
static bool err_gc_unsafe(Tc *tc, Pos at, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    (void)tc_err(tc, at, E_400,
                 "a write through a '%s' handle requires `unsafe`; checked "
                 "mutation of GC-managed data goes through a cell "
                 "(`Cell`/`RefCell`)", ts);
    return false;
}

/* A write through an `own(T)` is a write to the owned value, and §10.1 makes
   `const` on an `own(T)` binding deep: only `var p: own(T)` permits mutating
   what `p` owns, exactly as `^p` does (§10.4 deref-borrowing).  The write is
   therefore not an immutable-*binding* error — the binding is never assigned —
   and saying so sent the reader to the wrong place (`o` cannot be made
   mutable when it is a parameter; `var o: own(T)` can).  Name the deep-const
   rule and the type of the owned place instead, keeping E003, the code this
   tree already gives an immutable place (§15.2 has no separate code for deep
   `const`; the shared-borrow case keeps its own wording from err_shared). */
static bool err_own_deep_const(Tc *tc, Pos at, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, t, ts, sizeof ts);
    (void)tc_err(tc, at, E_003,
                 "cannot write through '%s': a `const` `own(T)` binding is "
                 "deep, so only a `var` owner permits mutating the owned "
                 "value", ts);
    return false;
}

static bool place_ok(Tc *tc, const HirExpr *e, Pos at);

static int own_place_mutability(const HirExpr *e);

/* The mutability of the place a projection (`e.f`, `e[i]`, `e.0`) writes
   through, decided by the type its base auto-dereferences (§7.2): `mut` is
   exclusive whatever holds it, `own` is the deep-`const` question of §10.1,
   and `ref`, `ptr` and `gc` keep their own rules and diagnostics. */
static int projection_mutability(const HirExpr *base) {
    const Type *t = base ? ty_prune(base->ty) : NULL;

    if (!t)
        return -1;
    switch (t->kind) {
    case TY_MUT:
    case TY_SLICE_MUT:
        return 1;
    case TY_OWN:
        return own_place_mutability(base);
    case TY_REF:
    case TY_PTR:
    case TY_GC:
    case TY_PARAM:
        return -1;
    default:
        return own_place_mutability(base);
    }
}

/* The mutability of the place a write through `own(T)` lands in, answering the
   deep-`const` question of §10.1 and not the "is this an unsafe operation?"
   question of §12.3: writing through an owner is safe code (the unsafe list
   names raw pointers, never `own`), and what it needs is a mutable owner.

   Returns 1 when the owned place is mutable, 0 when it is deep-`const` because
   its root binding is not `var`, and -1 when the walk reaches a base with its
   own rule (`ref`, `ptr`, `gc`, a method value, a non-place): the caller then
   defers to place_ok, which keeps the shared-borrow, const-pointee and
   not-a-place diagnostics exactly as they were. */
static int own_place_mutability(const HirExpr *e) {
    const Type *t;

    if (!e)
        return -1;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        if (!e->def)
            return -1;
        /* Only a binding can be deep-`const`: a name that resolved to a field
           or another item is not one, and the existing diagnostic of place_ok
           is left to speak there. */
        if (e->def->kind != DK_LOCAL && e->def->kind != DK_PARAM &&
            e->def->kind != DK_VAR && e->def->kind != DK_CONST)
            return -1;
        if (e->def->kind == DK_CONST)
            return 0;
        return (e->def->flags & DF_MUTABLE) ? 1 : 0;
    case HX_MEMBER:
        if (e->def && e->def->kind == DK_METHOD)
            return -1;
        /* A projection is as mutable as the place it projects from, and
           auto-dereference of the base decides that place by the base type
           (§7.2): through a `mut` borrow it is mutable whatever holds the
           borrow, through an `own` it is the owner's deep-`const` question,
           and through a `ref`, a raw pointer or a `gc` handle the projection
           keeps that base's own rule and diagnostic. */
        return projection_mutability(e->a);
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
    case HK_FIELD_TUPLE:
        return projection_mutability(e->a);

    case HX_DEREF:
    case HK_DEREF_BI:
    case HX_UNARY:
        if (e->kind == HX_UNARY && e->op != UN_DEREF)
            return -1;
        t = e->a ? ty_prune(e->a->ty) : NULL;
        if (!t)
            return -1;
        if (t->kind == TY_MUT)
            return 1;    /* an exclusive view is mutable whatever holds it */
        if (t->kind != TY_OWN)
            return -1;   /* ref/ptr/gc keep their own rule and diagnostic */
        return own_place_mutability(e->a);
    case HK_TEMP:
        return 1;
    default:
        return -1;
    }
}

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
        /* Not the raw-pointer answer: writing through an owner is not on
           §12.3's unsafe list, so it needs no `unsafe` and is never E400.
           What §10.1 requires is a mutable owner, because `const` on an
           `own(T)` binding is deep; a write through an owner that is not
           `var` is that deep-`const` error, and it is described as such
           instead of as an assignment to the binding. */
        if (own_place_mutability(base) == 0)
            return err_own_deep_const(tc, at, t);
        return place_ok(tc, base, at);
    case TY_MUT:
    case TY_SLICE_MUT:
    case TY_PARAM:
        /* An exclusive view (`mut`) is a place whatever holds it, and an
           unsubstituted parameter keeps its own row. */
        return true;
    case TY_GC:
        /* Not the `own` answer and not a binding question: a `gc(T)` handle
           is `Copy`, aliases at run time, and §11.4 makes safe mutation of
           its pointee go through a cell, with `unsafe` the only direct
           route.  So the write is an unsafe operation outside `unsafe`
           (§12.4), whether the binding is `var` or not. */
        if (!tc->in_unsafe)
            return err_gc_unsafe(tc, at, t);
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
            return err_immutable(tc, at, e->def);
        if (!(e->def->flags & DF_MUTABLE))
            return err_immutable(tc, at, e->def);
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
    case HK_DYN_INDEX:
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
    /* Through check_expr, not check_binary: `p += 1` is pointer arithmetic
       (§7.3), and the binary flag F2_NEEDS_UNSAFE must reach the one gate
       that turns it into E400 (ISS-200). */
    return check_expr(tc, &bin, NULL);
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
