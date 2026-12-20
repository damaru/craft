#include "sema/tc.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/closure.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"
#include "sema/traits.h"

/* M3c C12: the allocation and ownership rules of language.md §13.1.  The
   table in builtin.c maps each name to a rule; the rule id lives there and is
   not exported, so this file dispatches on the interned name of the rule it is
   handed rather than on a numeric id.  Every form here has been checked for
   argument kind and arity before the rule runs (E308, E300), so a type form
   arrives with its elaborated type in a->ty and a value form still needs
   check_expr.

   `box`/`try_box` take any T.  `box_zeroed`/`try_box_zeroed` require T to be
   Zeroable (§6.1, Q52), the gap C11 left.  `free`/`unbox` take own(T);
   `unbox` moves the T out and is unsafe.  `drop` consumes a value: a type
   argument is E308, a borrowed place is E300, and any other value is accepted,
   because §13.1 makes dropping a value that needs no drop a no-op move. */

/* builtin.c publishes the unit interner here; rules[].name is a Sym of it. */
extern Interner *tc_vec_interner;

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static const char *rule_name(const BuiltinRule *rule) {
    const char *s;

    if (!tc_vec_interner)
        return "builtin";
    s = intern_str(tc_vec_interner, rule->name, NULL);
    return s ? s : "builtin";
}

static HirExpr *arg_at(HirExpr *call, uint32_t i) {
    return (call && i < call->list.n) ? call->list.v[i] : NULL;
}

static const Type *check_val(Tc *tc, HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    return a ? check_expr(tc, a, NULL) : NULL;
}

static const Type *type_val(HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    if (!a || !a->ty || has_err(a->ty))
        return NULL;
    return a->ty;
}

static const Type *fail(Tc *tc, HirExpr *call, const char *name,
                        const char *what) {
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_300, "builtin '%s' expects %s", name, what);
}

static const Type *rule_err(Tc *tc, HirExpr *call, const char *name) {
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_399, "builtin '%s' is not implemented yet",
                  name);
}

static const Type *mk_option(Tc *tc, const Type *t) {
    const Type *args[1];

    if (!tc->wk || !tc->wk->option)
        return NULL;
    args[0] = t;
    return ty_adt(tc->tctx, tc->wk->option, args, 1, NULL, 0, NULL, 0);
}

static const Type *mk_result(Tc *tc, const Type *a, const Type *b) {
    const Type *args[2];

    if (!tc->wk || !tc->wk->result)
        return NULL;
    args[0] = a;
    args[1] = b;
    return ty_adt(tc->tctx, tc->wk->result, args, 2, NULL, 0, NULL, 0);
}

static const Type *zeroed_arg(Tc *tc, HirExpr *call, const char *name) {
    const Type *T = type_val(call, 0);
    char what[96];

    if (!T)
        return ty_err(tc->tctx);
    snprintf(what, sizeof what, "the type argument of '%s'", name);
    if (!tc_require_zeroable(tc, T, arg_at(call, 0)->pos, what)) {
        call->ty = ty_err(tc->tctx);
        return call->ty;
    }
    return T;
}

const Type *builtin_alloc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                          const Expect *ex) {
    TyCtx *tt = tc->tctx;
    const char *name = rule_name(rule);
    const Type *v, *T, *r;

    (void)ex;
    if (strcmp(name, "box") == 0) {
        v = check_val(tc, call, 0);
        if (!v || has_err(v))
            return ty_err(tt);
        return ty_own(tt, v);
    }
    if (strcmp(name, "box_zeroed") == 0) {
        T = zeroed_arg(tc, call, name);
        if (!T || has_err(T))
            return ty_err(tt);
        return ty_own(tt, T);
    }
    if (strcmp(name, "try_box") == 0) {
        v = check_val(tc, call, 0);
        if (!v || has_err(v))
            return ty_err(tt);
        r = mk_result(tc, ty_own(tt, v), v);
        return r ? r : rule_err(tc, call, name);
    }
    if (strcmp(name, "try_box_zeroed") == 0) {
        T = zeroed_arg(tc, call, name);
        if (!T || has_err(T))
            return ty_err(tt);
        r = mk_option(tc, ty_own(tt, T));
        return r ? r : rule_err(tc, call, name);
    }
    if (strcmp(name, "free") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind == TY_GC) {
            call->ty = ty_err(tt);
            return tc_err(tc, call->pos, E_012,
                          "cannot 'free' a gc value");
        }
        if (v->kind != TY_OWN)
            return fail(tc, call, name, "an own(T) pointer");
        return ty_prim(tt, P_VOID);
    }
    if (strcmp(name, "unbox") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_OWN)
            return fail(tc, call, name, "an own(T) pointer");
        /* §13.1, generics.md §6: unbox moves the T out of an own(T) and frees
           the shell; it is an ownership operation, not an unsafe one, so it
           must not carry F2_NEEDS_UNSAFE (ISS-200: check_expr now enforces
           the flag). */
        return v->elem;
    }
    if (strcmp(name, "drop") == 0) {
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind == TY_REF || v->kind == TY_MUT)
            return fail(tc, call, name, "a value, not a borrowed place");
        return ty_prim(tt, P_VOID);
    }
    return rule_err(tc, call, name);
}
