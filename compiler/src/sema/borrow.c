#include "sema/tc.h"
#include "dyn/dyn.h"

#include <string.h>

#include "base/codes.h"
#include "dyn_check.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "syntax/ast.h"

/* M3b B18: `&x`, `^x` and `*p` (language.md §7.2, Q122, Q155).

   A borrow result is fixed by the place type alone: `own(T)`/`gc(T)` are
   deref-borrowed to the pointee, `mut(a, T)` is reborrowed, `ref(a, T)` makes
   `&p` the copy `p` and `^p` E003, a type satisfying `Deref` goes through the
   deref_adjust slot, and every other place is borrowed as `ref(_, T)` or
   `mut(_, T)`.  A non-place operand becomes an owner temporary (Q140) and the
   borrow is then formed on that temporary place.  Every HK_BORROW_CORE built
   here carries BO_USER; later milestones build the other origins. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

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

/* Whether `e` is a field or element projection reached by auto-deref of a
   shared view: `p.f` and `p[i]` on `p: ref(...)` read through the shared
   borrow, so an exclusive borrow of them would write through a `ref(T)`
   (spec/borrow-checker.md §10.4, "Writing through a ref(T) borrow is error
   E003").  The walk stops being exclusive at such a base. */
static bool base_shared(const HirExpr *e) {
    const Type *t = (e && e->a) ? ty_prune(e->a->ty) : NULL;

    return t && t->kind == TY_REF;
}

/* Whether an exclusive borrow may be formed on the place: its root binding is
   `var`, or it is a temporary, or it is reached through an exclusive-capable
   pointer (`mut`, `own`, `gc`, a non-const raw pointer).  A `ref` operand is
   rejected before this check by check_borrow, and a projection that
   auto-derefs a `ref` is rejected here. */
static bool place_mutable(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const Type *t = ty_prune(e->ty);

        /* An exclusive view (`mut(a, T)`) is itself a mutable place: a
           method parameter `self: mut(S)` or a `mut` binding can assign its
           fields and borrow them exclusively (§6.7, §10.4).  A binding is a
           `var` or its type carries the exclusive right; `ref`, `own` and
           `gc` do not become mutable by name alone. */
        if (t && t->kind == TY_MUT)
            return true;
        return e->def && (e->def->flags & DF_MUTABLE);
    }
    case HX_MEMBER:
        return !is_method_value(e) && !base_shared(e) && place_mutable(e->a);
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_DYN_INDEX: {
        /* `p[i]` on a raw pointer is the place `*(p + i)` (ISS-216): its
           mutability is the pointee's, as for `*p`, whatever holds `p`. */
        const Type *t = e->a ? ty_prune(e->a->ty) : NULL;

        if (t && t->kind == TY_PTR)
            return !(t->elem && ty_prune(t->elem)->kind == TY_CONST);
        return !base_shared(e) && place_mutable(e->a);
    }
    case HK_FIELD_TUPLE:
        return !base_shared(e) && place_mutable(e->a);
    case HX_DEREF:
    case HK_DEREF_BI: {
        const Type *t = ty_prune(e->a ? e->a->ty : NULL);

        if (!t)
            return false;
        switch (t->kind) {
        case TY_MUT:
            return true;         /* reborrow of an exclusive view */
        case TY_OWN:
            /* `^p` on an own(T) place borrows *p and needs `var p`
               (spec/borrow-checker.md §10.4, deref-borrowing; `const` on an
               own(T) binding is deep, §10.1), so the walk must not grant
               exclusivity the own place itself does not have. */
            return place_mutable(e->a);
        case TY_GC:
            /* Forming `^g` on a gc(T) is E001 and "only `&g` is permitted"
               (§10.4); that holds for `^*g` too, so a gc pointee is never an
               exclusive place. */
            return false;
        case TY_PTR:
            t = ty_prune(t->elem);
            return !(t && t->kind == TY_CONST);
        default:
            return false;
        }
    }
    case HK_TEMP:
        return true;
    default:
        return false;
    }
}

static const Type *bad(Tc *tc, HirExpr *e, unsigned code, const char *msg,
                       const Type *t) {
    char ts[192];

    ts[0] = '?';
    ts[1] = '\0';
    if (t)
        ty_str_buf(tc->tctx, t, ts, sizeof ts);
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, code, "%s '%s'", msg, ts);
}

/* Whether an exclusive access reaches gc-managed data through `e`: the place
   itself is a gc(T) handle, or a deref, field, index or tuple projection whose
   base is one.  Walking the base types, not just the place root, catches
   `^*g`, `^g.x`, `^g[0]` and `^(h).x` with `h: var gc(T)` alike. */
static bool place_gc(const HirExpr *e) {
    const Type *bt;

    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
    case HK_TEMP: {
        bt = ty_prune(e->ty);
        return bt && bt->kind == TY_GC;
    }
    case HX_MEMBER:
        if (is_method_value(e))
            return false;
        goto through;
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
    case HK_FIELD_TUPLE:
        goto through;
    case HX_DEREF:
    case HK_DEREF_BI:
        goto through;
    case HX_UNARY:
        if (e->op != UN_DEREF)
            return false;
    through:
        bt = ty_prune(e->a ? e->a->ty : NULL);
        if (bt && bt->kind == TY_GC)
            return true;
        return place_gc(e->a);
    default:
        return false;
    }
}

/* ISS-210: the one decision point for §10.4/§11.4's rule that safe code may
   form only shared borrows of gc-managed data -- forming an exclusive borrow
   of it in safe code is E001, and inside `unsafe` the access is the unchecked
   route the spec names.  Both `^g` (the handle itself) and `^*g` / `^g.x` /
   `^g[0]` / `^g[..]` (the pointee through a handle) are the same rule, so they
   reach this one gate instead of each construct re-deciding it (the ISS-173
   mistake).  Returns true when the access is gc-managed and therefore handled
   here: allowed inside `unsafe`, or already reported as E001 (e->ty is the
   error type) in safe code.  Returns false for every other place, which keeps
   the ordinary E003 immutability rule for a genuinely immutable non-gc place. */
bool tc_excl_gc_gate(Tc *tc, HirExpr *e, const HirExpr *place, const Type *t) {
    const Type *pt = t ? ty_prune(t) : NULL;

    if (!(pt && pt->kind == TY_GC) && !place_gc(place))
        return false;
    if (tc->in_unsafe)
        return true;
    bad(tc, e, E_001,
        "cannot form an exclusive borrow of gc-managed data in safe code "
        "(use `unsafe` or a cell) of type", pt ? pt : t);
    return true;
}

static HirCore *core_new(Tc *tc, HirExpr *e, uint32_t kind) {
    HirCore *c = arena_alloc(tc->sema->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = kind;
    e->ext = c;
    return c;
}

static const Type *mk_borrow(Tc *tc, HirExpr *e, HirExpr *place, bool excl,
                             bool temp, BorrowOrigin origin, const Type *ty) {
    HirCore *c;

    e->kind = HK_BORROW_CORE;
    e->a = place;
    e->ty = ty;
    c = core_new(tc, e, HK_BORROW_CORE);
    c->u.borrow.excl = excl;
    c->u.borrow.temp = temp;
    c->u.borrow.origin = origin;
    return ty;
}

static const Type *mk_deref(Tc *tc, HirExpr *e, HirExpr *operand, TyKind kind,
                            const Type *ty) {
    HirCore *c;

    e->kind = HK_DEREF_BI;
    e->a = operand;
    e->ty = ty;
    c = core_new(tc, e, HK_DEREF_BI);
    c->u.deref.kind = kind;
    return ty;
}

static HirExpr *mk_temp(Tc *tc, Pos pos, HirExpr *owner, const Type *ty) {
    HirExpr *t = hexpr_new(tc->sema, (HirExprKind)HK_TEMP, pos);
    HirCore *c = core_new(tc, t, HK_TEMP);

    c->u.temp.scope = TMP_STMT;
    t->a = owner;
    t->ty = ty;
    return t;
}

static const Type *deref_adjust(Tc *tc, HirExpr *e, const Expect *ex) {
    const TcRow *row = tc_slot(tc, TC_SLOT_DEREF_ADJUST);

    if (!row || !row->fn.expr)
        return NULL;
    return row->fn.expr(tc, e, ex);
}

/* Q155: whether the type satisfies the prelude `Deref(T, U)`.  The level-0
   host answers NOMATCH, so ordinary ADT values keep the Q122 default row. */
static bool is_deref_type(Tc *tc, Pos pos, const Type *t) {
    const Type *args[2];
    const Type *const *out = NULL;
    const void *sat = NULL;

    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || has_err(t))
        return false;
    if (!tc->wk || !tc->wk->req_deref || !tc->sat || !tc->sat->query)
        return false;
    args[0] = t;
    args[1] = ty_var(tc->tctx, VK_GENERAL, pos, false);
    return tc->sat->query(tc->sat->self, tc->tctx, tc->wk->req_deref, args, 2,
                          &out, &sat) == SAT_MATCH;
}

static bool borrow_excl(const HirExpr *e) {
    /* HX_BORROW carries the operator in `op`, as HX_UNARY does. */
    return e->op == UN_MUTADDR;
}

static const Type *borrow_type(Tc *tc, const Type *t, bool excl) {
    if (t->kind == TY_OWN || t->kind == TY_GC || t->kind == TY_MUT)
        return excl ? ty_mut(tc->tctx, elided(tc), t->elem)
                    : ty_ref(tc->tctx, elided(tc), t->elem);
    return excl ? ty_mut(tc->tctx, elided(tc), t)
                : ty_ref(tc->tctx, elided(tc), t);
}

const Type *check_borrow(Tc *tc, HirExpr *e, const Expect *ex) {
    Expect sub;
    const Type *t, *r;
    HirExpr *place;
    bool excl, temp;

    (void)ex;
    if (!e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "borrow expression without an operand");
    }

    /* `&a[..]` and `^a[..]` are the shared and exclusive range-index forms
       (Q106, Q139), not borrows of a slice value: type the view under the
       matching place context and adopt its node. */
    if (e->a->kind == HX_SLICEOP || e->a->kind == HK_VIEW) {
        sub.ty = NULL;
        sub.cx = borrow_excl(e) ? CX_EXCL : CX_SHARED;
        t = check_expr(tc, e->a, &sub);
        if (!t)
            return NULL;
        t = ty_prune(t);
        if (t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR))) {
            e->ty = t;
            return t;
        }
        *e = *e->a;
        e->ty = t;
        return t;
    }

    excl = borrow_excl(e);
    temp = !is_place(e->a);
    sub.ty = NULL;
    sub.cx = temp ? CX_VALUE : (excl ? CX_EXCL : CX_SHARED);
    t = check_expr(tc, e->a, &sub);
    if (!t)
        return NULL;
    t = ty_prune(t);
    if (has_err(t)) {
        e->ty = t;
        return t;
    }
    if (temp) {
        e->a = mk_temp(tc, e->pos, e->a, t);
        place = e->a;
    } else {
        place = e->a;
    }

    /* M4d MD-2: reborrow of a trait-object place (generics.md §5).  `&d` on a
       dyn_ref, dyn_mut or dyn_own place yields dyn_ref(b, R); `^d` on a
       dyn_mut place or a `var` dyn_own place yields dyn_mut(b, R); `^d` on a
       dyn_ref place is E003. */
    if (t->kind == TY_DYN) {
        const Type *rt;

        if (excl && (t->aux & 3) == DYN_REF)
            return bad(tc, e, E_003,
                       "cannot exclusively borrow through a shared trait object of type", t);
        if (excl && (t->aux & 3) == DYN_OWN && !place_mutable(place))
            return bad(tc, e, E_003,
                       "cannot exclusively borrow an immutable place of type", t);
        rt = tc_dyn_reborrow_type(tc, t, excl);
        if (!rt) {
            e->ty = ty_err(tc->tctx);
            return e->ty;
        }
        return mk_borrow(tc, e, place, excl, temp, BO_USER, rt);
    }

    if (excl && t->kind == TY_REF)
        return bad(tc, e, E_003,
                   "cannot exclusively borrow through a shared reference of type", t);
    if (excl && tc_excl_gc_gate(tc, e, place, t)) {
        if (e->ty && e->ty->kind == TY_ERR)
            return e->ty;
    } else if (excl && t->kind != TY_MUT && !place_mutable(place)) {
        return bad(tc, e, E_003,
                   "cannot exclusively borrow an immutable place of type", t);
    }
    if (!excl && t->kind == TY_REF) {
        *e = *place;
        e->ty = t;
        return t;
    }

    if (is_deref_type(tc, e->pos, t)) {
        r = deref_adjust(tc, e, ex);
        if (r) {
            e->ty = r;
            return r;
        }
    }
    return mk_borrow(tc, e, place, excl, temp, BO_USER, borrow_type(tc, t, excl));
}

const Type *check_deref(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t, *r;
    TyKind kind;

    if (!e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "deref expression without an operand");
    }

    t = check_expr(tc, e->a, NULL);
    if (!t)
        return NULL;
    t = ty_prune(t);
    if (has_err(t)) {
        e->ty = t;
        return t;
    }
    kind = (TyKind)t->kind;

    r = tc_param_route(tc, e, PU_DEREF, t);
    if (r) {
        e->ty = r;
        return r;
    }

    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
        return mk_deref(tc, e, e->a, kind, t->elem);
    case TY_PTR:
        /* §12.3: dereferencing a raw pointer, reading or writing through it,
           is an `unsafe` operation.  The flag records the operation; the one
           gate in check_expr reports it outside `unsafe` (ISS-200), so the
           read, the write that assign.c's place_ok used to reject, and any
           other route through this node all share one enforcement point.  A
           field write `p.x = e` has no deref node and stays with place_ok /
           base_ok in assign.c. */
        e->flags2 |= (uint32_t)F2_NEEDS_UNSAFE;
        if (t->elem && t->elem->kind == TY_CONST)
            return mk_deref(tc, e, e->a, kind, t->elem->elem);
        return mk_deref(tc, e, e->a, kind, t->elem);
    case TY_ADT:
        if (is_deref_type(tc, e->pos, t)) {
            r = deref_adjust(tc, e, ex);
            if (r) {
                e->ty = r;
                return r;
            }
        }
        return bad(tc, e, E_300, "cannot dereference a value of type", t);
    default:
        return bad(tc, e, E_300, "cannot dereference a value of type", t);
    }
}
