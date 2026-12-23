#include "sema/tc.h"
#include "dyn/dyn.h"

#include <string.h>

#include "sema/hir_core.h"
#include "syntax/ast.h"
#include "sema/sugar.h"

/* typeck D02: the one auto-deref resolution order of Q155 (language.md §7.2).

  An operand is first taken at its own type; if that is a built-in wrapper
  (ref/mut/own/gc, or an array seen as a slice) the wrapper is stripped, and
  at an ADT that satisfies the prelude `Deref(T, U)` the single user step to
  `U` is taken, after which the built-in steps of `U` follow. The user step
  is taken at most once per lookup, so `Deref` never chains; callers that
  want a second level write `*`. `AutoDeref` reports the resolved type and
  the steps from the operand type to it, and `user` records that the one
  permitted Deref step was used.

  A raw `ptr(T)` is not a built-in step (language.md §7.2): field
  access and method calls through a raw pointer require an explicit `*`
  (`(*p).f`, `(*p).m`), and raw indexing `p[i]` is the built-in rule of
  index.c.

  The recorded steps distinguish them: an array-to-slice view is ADJ_VIEW, a
  built-in wrapper deref is ADJ_DEREF, and the requirement call is
  ADJ_USER_DEREF. `user` still records that the one permitted Deref step was
  used. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool is_method_value(const HirExpr *e) {
    return e && e->def && e->def->kind == DK_METHOD;
}

/* One built-in step of t, recording the kind of transition. Returns ADJ_NONE
   and leaves *out untouched when t is not a built-in wrapper. An array is
   viewed as a shared slice, or as a mutable slice in an exclusive context. */
static AdjStep builtin_step(Tc *tc, const Type *t, PlaceCx cx,
                            const Type **out) {
    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
        *out = ty_prune(t->elem);
        return ADJ_DEREF;
    case TY_ARRAY:
        *out = ty_slice(tc->tctx, region_elided(tc->tctx), t->elem,
                        cx == CX_EXCL);
        return ADJ_VIEW;
    default:
        return ADJ_NONE;
    }
}

bool autoderef_deref(Tc *tc, const Type *t, const Type **out) {
    const Type *args[2];
    const Type *const *o = NULL;
    const void *sat = NULL;

    if (out)
        *out = NULL;
    if (!tc || !tc->tctx || !out)
        return false;
    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || has_err(t))
        return false;
    if (!tc->wk || !tc->wk->req_deref || !tc->sat || !tc->sat->query)
        return false;
    args[0] = t;
    args[1] = ty_var(tc->tctx, VK_GENERAL, (Pos){ 0 }, false);
    if (tc->sat->query(tc->sat->self, tc->tctx, tc->wk->req_deref, args, 2,
                       &o, &sat) != SAT_MATCH)
        return false;
    if (!o || !o[1])
        return false;
    *out = ty_prune(o[1]);
    return *out != NULL;
}

AutoDeref autoderef(Tc *tc, const Type *t, PlaceCx cx, Pos at) {
    AutoDeref r;

    memset(&r, 0, sizeof r);
    r.ty = ty_prune(t);
    if (!tc || !tc->tctx || !r.ty || r.ty->kind == TY_ERR || has_err(r.ty))
        return r;

    while (r.adj.n < ADJ_MAX) {
        const Type *next = NULL;
        AdjStep st = builtin_step(tc, r.ty, cx, &next);

        if (st != ADJ_NONE) {
            r.adj.step[r.adj.n++] = st;
            r.ty = next;
            continue;
        }
        if (!r.user) {
            const Type *u = NULL;

            if (autoderef_deref(tc, r.ty, &u) && u && ty_prune(u) != r.ty) {
                r.adj.step[r.adj.n++] = ADJ_USER_DEREF;
                r.user = true;
                r.ty = ty_prune(u);
                continue;
            }
        }
        break;
    }
    (void)at;
    return r;
}

/* ---- Place queries shared with the typeck checkers ---- */

/* A place is a binding, a variable, a const's storage, a field, an element or
   a dereference of a place; a temporary (HK_TEMP) is not a place. */
bool tc_is_place(const HirExpr *e) {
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
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

/* The projection `e` is reached by auto-deref of a shared view: `p.f` and
   `p[i]` on `p: ref(...)` read through the shared borrow, so writing them is
   E003 (spec/borrow-checker.md §10.4). */
static bool base_shared(const HirExpr *e) {
    const Type *t = (e && e->a) ? ty_prune(e->a->ty) : NULL;

    return t && t->kind == TY_REF;
}

/* Whether an exclusive borrow or write may be formed on the place: its root
   binding is `var`, or it is reached through an exclusive-capable pointer
   (`mut`, `own`, `gc`, a raw pointer to a non-const type). A projection that
   auto-derefs a `ref` is not exclusive. */
bool tc_place_mutable(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const Type *t = ty_prune(e->ty);

        /* An exclusive view (`mut(a, T)`) is itself a mutable place: a
           method parameter `self: mut(S)` or a `mut` binding can assign its
           fields and borrow them exclusively (§6.7, §10.4). A binding is a
           `var` or its type carries the exclusive right; `ref`, `own` and
           `gc` do not become mutable by name alone. */
        if (t && t->kind == TY_MUT)
            return true;
        return e->def && (e->def->flags & DF_MUTABLE);
    }
    case HX_MEMBER:
        return !is_method_value(e) && !base_shared(e) && tc_place_mutable(e->a);
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_DYN_INDEX:
        /* A raw-pointer index `p[i]` is the place `*(p + i)`: its mutability
           is the pointee's, exactly as for `*p`, not the binding's. */
        {
            const Type *t = e->a ? ty_prune(e->a->ty) : NULL;

            if (t && t->kind == TY_PTR)
                return !(t->elem && ty_prune(t->elem)->kind == TY_CONST);
        }
        return !base_shared(e) && tc_place_mutable(e->a);
    case HK_FIELD_TUPLE:
        return !base_shared(e) && tc_place_mutable(e->a);
    case HX_DEREF:
    case HK_DEREF_BI:
    case HX_UNARY: {
        const Type *t;

        if (e->kind == HX_UNARY && e->op != UN_DEREF)
            return false;
        t = ty_prune(e->a ? e->a->ty : NULL);
        if (!t)
            return false;
        switch (t->kind) {
        case TY_MUT:
            return true;         /* reborrow of an exclusive view */
        case TY_OWN:
            /* `^p` on an own(T) place needs `var p` (§10.4), and `const` on
               an own(T) binding is deep (§10.1): the walk must not grant what
               the own place itself lacks. */
            return tc_place_mutable(e->a);
        case TY_GC:
            return false;        /* §10.4: only `&g` is permitted */
        case TY_PTR:
            return !(t->elem && ty_prune(t->elem)->kind == TY_CONST);
        default:
            return false;
        }
    }
    default:
        return false;
    }
}
