#include "sema/tc.h"
#include "dyn/dyn.h"

#include <string.h>

#include "base/codes.h"
#include "sema/closure.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"

/* typeck C13: the misc builtin group of language.md §13.1 -- swap, replace,
   take, raw_ptr, the volatile pair, trap/unreachable, sleep/checkpoint and
   get_unchecked/_mut. C11 put the table in builtin.c and a first version of
   these rules there; this file owns the group now. The rule is identified by
   the interned declaration name in `rule->name`, the same Sym the table
   matched, because the numeric rule ids belong to builtin.c.

   Only typing lives here. The unsafe builtins mark the call F2_NEEDS_UNSAFE,
   the operation record check_expr's single gate turns into E400 outside an
   `unsafe` block. raw_ptr is not one of them: §13.1 calls the
   call itself safe and puts `unsafe` on using the pointer, so the flag
   belongs to the uses (deref, arithmetic, cast, field access), not here. A
   rule whose result the typeck layer cannot express reports E399 rather than
   inventing a type. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static HirExpr *arg_at(HirExpr *call, uint32_t i) {
    return (call && i < call->list.n) ? call->list.v[i] : NULL;
}

static const Type *check_val(Tc *tc, HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    return a ? check_expr(tc, a, NULL) : NULL;
}

static const Type *coerce_val(Tc *tc, HirExpr *call, uint32_t i,
                              const Type *want) {
    HirExpr *a = arg_at(call, i);

    return a ? tc_coerce(tc, a, want) : NULL;
}

/* The written place forms of §7.2; a temporary is never one. */
static bool is_place(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL: case HX_QUAL: case HX_DEF: case HX_MEMBER: case HX_INDEX:
    case HX_DEREF: case HK_INDEX_BI: case HK_DYN_INDEX: case HK_DEREF_BI: case HK_FIELD_TUPLE:
        return true;
    default:
        return false;
    }
}

static bool int_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t) ||
           (t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT);
}

static const char *rule_name(Tc *tc, const BuiltinRule *r) {
    if (!tc->names || !r->name)
        return "?";
    return intern_str(tc->names, r->name, NULL);
}

static const Type *fail(Tc *tc, HirExpr *call, const char *nm, const char *what) {
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_300, "builtin '%s' expects %s", nm, what);
}

static const Type *no_place(Tc *tc, HirExpr *call) {
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_306,
                  "raw_ptr of an array, slice or str requires a place");
}

static const Type *mk_result(Tc *tc, const Type *a, const Type *b) {
    const Type *args[2];

    if (!tc->wk || !tc->wk->result)
        return NULL;
    args[0] = a;
    args[1] = b;
    return ty_adt(tc->tctx, tc->wk->result, args, 2, NULL, 0, NULL, 0);
}

static const Type *mk_cancelled_result(Tc *tc) {
    HirDef *can = wk_get(tc->sema, WK_CANCELLED);
    const Type *ct;

    if (!can)
        return NULL;
    ct = ty_adt(tc->tctx, can, NULL, 0, NULL, 0, NULL, 0);
    if (!ct)
        return NULL;
    return mk_result(tc, ty_prim(tc->tctx, P_VOID), ct);
}

/* The place an exclusive borrow argument names, or NULL when the argument is
   not a borrow of a place (a `mut` value passed through by type). A reborrow
   coercion wraps the borrow, so look through HK_COERCE too. */
static const HirExpr *borrow_place(const HirExpr *arg) {
    while (arg && arg->kind == HK_COERCE && arg->a)
        arg = arg->a;
    if (!arg)
        return NULL;
    if (arg->kind == HK_BORROW_CORE || arg->kind == HX_BORROW)
        return arg->a;
    return NULL;
}

/* Whether two index expressions are the same value as far as this check can
   see. Only equal integer literals are recognised; a computed index that
   happens to be equal is not, and that is reported as a limitation. */
static bool same_index(const HirExpr *a, const HirExpr *b) {
    if (a == b)
        return true;
    if (!a || !b || a->kind != b->kind)
        return false;
    if (a->kind == HX_INT && !a->lit.u.i.overflow && !b->lit.u.i.overflow)
        return a->lit.u.i.mag == b->lit.u.i.mag;
    return false;
}

/* Structural place identity. `swap(^a, ^a)` and `swap(^a.f, ^a.f)` match;
   `swap(^a, ^a.f)` does not, even though the places overlap (see report). */
static bool same_place(const HirExpr *a, const HirExpr *b) {
    if (a == b)
        return true;
    if (!a || !b || a->kind != b->kind)
        return false;
    switch (a->kind) {
    case HX_LOCAL: case HX_DEF: case HX_QUAL:
        return a->def && a->def == b->def;
    case HX_MEMBER:
        return a->name == b->name && same_place(a->a, b->a);
    case HK_FIELD_TUPLE:
        return a->other == b->other && same_place(a->a, b->a);
    case HX_INDEX: case HK_INDEX_BI: case HK_DYN_INDEX:
        return same_place(a->a, b->a) && same_index(a->b, b->b);
    case HX_DEREF: case HK_DEREF_BI:
        return same_place(a->a, b->a);
    default:
        return false;
    }
}

static const Type *run_swap(Tc *tc, HirExpr *call, const char *nm) {
    TyCtx *tt = tc->tctx;
    const Type *v, *T;
    const Region *rg;
    const HirExpr *p0, *p1;

    v = ty_prune(check_val(tc, call, 0));
    if (!v || has_err(v))
        return ty_err(tt);
    if (v->kind != TY_MUT)
        return fail(tc, call, nm, "two exclusive borrows");
    T = v->elem;
    rg = v->rg;

    v = ty_prune(check_val(tc, call, 1));
    if (!v || has_err(v))
        return ty_err(tt);
    if (v->kind != TY_MUT)
        return fail(tc, call, nm, "two exclusive borrows");
    if (has_err(coerce_val(tc, call, 1, ty_mut(tt, rg, T))))
        return ty_err(tt);

    p0 = borrow_place(arg_at(call, 0));
    p1 = borrow_place(arg_at(call, 1));
    if (p0 && p1 && same_place(p0, p1)) {
        call->ty = ty_err(tt);
        return tc_err(tc, call->pos, E_300,
                      "builtin 'swap' cannot swap a place with itself");
    }
    return ty_prim(tt, P_VOID);
}

/* A range view (`v[lo..hi]`) is lowered to a block whose tail is HK_VIEW.
   The view value is a temporary slice pointing into the original place, so
   raw_ptr can take its data pointer without requiring a named slice local. */
static bool is_view_expr(const HirExpr *e) {
    if (!e)
        return false;
    if (e->kind == HK_VIEW)
        return true;
    if (e->kind == HX_BLOCK && e->block && e->block->tail)
        return is_view_expr(e->block->tail);
    return false;
}
static const Type *run_raw_ptr(Tc *tc, HirExpr *call, const char *nm) {
    TyCtx *tt = tc->tctx;
    const Type *v = ty_prune(check_val(tc, call, 0));
    const Type *rt;

    if (!v || has_err(v))
        return ty_err(tt);
    if (v->kind == TY_SLICE || v->kind == TY_SLICE_MUT || v->kind == TY_ARRAY)
        rt = ty_ptr(tt, v->elem);
    else if (v->kind == TY_STR)
        rt = ty_ptr(tt, ty_prim(tt, P_U8));
    else
        return fail(tc, call, nm, "a slice, array or str");

    if (!is_place(arg_at(call, 0)) && !is_view_expr(arg_at(call, 0)))
        return no_place(tc, call);
    /* §13.1: the call itself is safe; "using the pointer requires unsafe", and
       each use (deref, arithmetic, ordered comparison, cast, field access) is
       itself an unsafe operation that carries F2_NEEDS_UNSAFE. Marking this
       call would make check_expr's gate reject every safe raw_ptr. */
    return rt;
}

static const Type *run_get_unchecked(Tc *tc, HirExpr *call, const char *nm,
                                     bool mut) {
    TyCtx *tt = tc->tctx;
    const Type *v = ty_prune(check_val(tc, call, 0));
    const Type *T = NULL, *rt = NULL, *idx;
    const Region *rg = NULL;

    if (!v || has_err(v))
        return ty_err(tt);
    if (mut) {
        if (v->kind == TY_MUT) {
            const Type *u = ty_prune(v->elem);

            if (u && (u->kind == TY_ARRAY || u->kind == TY_SLICE_MUT)) {
                T = u->elem;
                rg = v->rg;
            }
        } else if (v->kind == TY_SLICE_MUT) {
            T = v->elem;
            rg = v->rg;
        }
        if (!T)
            return fail(tc, call, nm, "a mut to an array or slice_mut");
        rt = ty_mut(tt, rg, T);
    } else {
        if (v->kind == TY_REF) {
            const Type *u = ty_prune(v->elem);

            if (u && (u->kind == TY_ARRAY || u->kind == TY_SLICE)) {
                T = u->elem;
                rg = v->rg;
            }
        } else if (v->kind == TY_SLICE) {
            T = v->elem;
            rg = v->rg;
        }
        if (!T)
            return fail(tc, call, nm, "a ref to an array or slice");
        rt = ty_ref(tt, rg, T);
    }

    idx = ty_prune(check_val(tc, call, 1));
    if (!idx || has_err(idx))
        return ty_err(tt);
    if (!int_like(idx))
        return fail(tc, call, nm, "an integer index");

    call->flags2 |= F2_NEEDS_UNSAFE;
    return rt;
}

const Type *builtin_misc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                         const Expect *ex) {
    TyCtx *tt = tc->tctx;
    const char *nm = rule_name(tc, rule);
    const Type *v, *T;

    (void)ex;
    if (strcmp(nm, "swap") == 0)
        return run_swap(tc, call, nm);

    if (strcmp(nm, "replace") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_MUT)
            return fail(tc, call, nm, "an exclusive borrow");
        T = v->elem;
        if (has_err(coerce_val(tc, call, 1, T)))
            return ty_err(tt);
        return T;
    }

    if (strcmp(nm, "take") == 0) {
        const Type *o;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_MUT)
            return fail(tc, call, nm, "an exclusive borrow of an Option");
        o = ty_prune(v->elem);
        if (!o || o->kind != TY_ADT || !tc->wk || o->decl != tc->wk->option)
            return fail(tc, call, nm, "an exclusive borrow of an Option");
        return o;
    }

    if (strcmp(nm, "raw_ptr") == 0)
        return run_raw_ptr(tc, call, nm);

    if (strcmp(nm, "get_unchecked") == 0)
        return run_get_unchecked(tc, call, nm, false);
    if (strcmp(nm, "get_unchecked_mut") == 0)
        return run_get_unchecked(tc, call, nm, true);

    if (strcmp(nm, "volatile_read") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_PTR)
            return fail(tc, call, nm, "a ptr(T)");
        T = v->elem;
        if (T && T->kind == TY_CONST)
            T = T->elem;
        call->flags2 |= F2_NEEDS_UNSAFE;
        return T;
    }

    if (strcmp(nm, "volatile_write") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_PTR)
            return fail(tc, call, nm, "a ptr(T)");
        if (v->elem && v->elem->kind == TY_CONST)
            return fail(tc, call, nm, "a ptr(T) to a writable T");
        T = v->elem;
        if (has_err(coerce_val(tc, call, 1, T)))
            return ty_err(tt);
        call->flags2 |= F2_NEEDS_UNSAFE;
        return ty_prim(tt, P_VOID);
    }

    if (strcmp(nm, "trap") == 0) {
        if (has_err(coerce_val(tc, call, 0, ty_str(tt, region_static(tt)))))
            return ty_err(tt);
        return ty_prim(tt, P_VOID);
    }
    if (strcmp(nm, "unreachable") == 0)
        return ty_prim(tt, P_VOID);

    if (strcmp(nm, "sleep") == 0) {
        if (has_err(coerce_val(tc, call, 0, ty_prim(tt, P_U64))))
            return ty_err(tt);
        T = mk_cancelled_result(tc);
        return T ? T : ty_err(tt);
    }
    if (strcmp(nm, "checkpoint") == 0) {
        T = mk_cancelled_result(tc);
        return T ? T : ty_err(tt);
    }

    call->ty = ty_err(tt);
    return tc_err(tc, call->pos, E_399, "builtin '%s' is not implemented yet",
                  nm);
}
