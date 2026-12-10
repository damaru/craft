#include "sema/tc.h"

#include "base/codes.h"
#include "syntax/ast.h"

/* M3b B15: prefix `-`, `!` and `~` (Q104, language.md §7.1).  Their operand
   type fixes the result type; only `!` changes it (`bool`).  A negative
   literal is typed by check_lit (B13), which owns the sign and the range
   obligation, so this file never re-implements that rule. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool int_var(const Type *t) {
    return t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT;
}

static bool num_var(const Type *t) {
    return t && t->kind == TY_VAR && t->var &&
           (t->var->vk == VK_INT || t->var->vk == VK_FLOAT);
}

static const Type *bad_operand(Tc *tc, HirExpr *e, const char *op, const char *want) {
    char ts[192];
    const Type *t = ty_prune(e->a ? e->a->ty : NULL);

    e->ty = ty_err(tc->tctx);
    if (t)
        ty_str_buf(tc->tctx, t, ts, sizeof ts);
    else
        ts[0] = '\0';
    return tc_err(tc, e->pos, E_300,
                  "unary '%s' requires %s, found '%s'", op, want, ts);
}

const Type *check_unary(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t, *r;

    if (!e)
        return NULL;
    /* `-<literal>`: B13 folds the sign into the literal's range obligation. */
    r = check_lit(tc, e, ex);
    if (r)
        return r;

    /* `&`, `^` and `*` belong to B18's borrow.c; HX_BORROW/HX_DEREF reach the
       same checkers through check_expr's own rows. */
    if (e->op == UN_ADDR || e->op == UN_MUTADDR)
        return check_borrow(tc, e, ex);
    if (e->op == UN_DEREF)
        return check_deref(tc, e, ex);
    if (!e->a)
        return tc_err(tc, e->pos, E_399, "unary operator without an operand");

    /* The result of `-` and `~` is the operand type, so the expected type can
       inform it; `!` always yields bool and gives the operand no expectation. */
    t = check_expr(tc, e->a, e->op == UN_NOT ? NULL : ex);
    if (!t)
        return NULL;
    t = ty_prune(t);
    if (has_err(t)) {
        e->ty = t;
        return t;
    }

    if (tc->dyn && tc->dyn->unary) {
        r = tc->dyn->unary(tc->dyn->self, tc, e, t);
        if (r) {
            e->ty = r;
            return r;
        }
    }

    if (t->kind == TY_VEC || t->kind == TY_MASK) {
        r = tc_vec_unop(tc, e, t);
        if (r) {
            e->ty = r;
            return r;
        }
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    r = tc_param_route(tc, e, PU_UNARY, t);
    if (r) {
        e->ty = r;
        return r;
    }

    switch (e->op) {
    case UN_NOT:
        if (!ty_is_prim(t, P_BOOL))
            return bad_operand(tc, e, "!", "a bool operand");
        r = t;
        break;
    case UN_NEG:
        if (!((t->kind == TY_PRIM && (ty_is_signed(t) || ty_is_float(t))) ||
              num_var(t)))
            return bad_operand(tc, e, "-", "a signed integer or float operand");
        r = t;
        break;
    case UN_BITNOT:
        if (!(ty_is_int(t) || int_var(t)))
            return bad_operand(tc, e, "~", "an integer operand");
        r = t;
        break;
    default:
        return tc_err(tc, e->pos, E_399, "unexpected unary operator %u", e->op);
    }
    e->ty = r;
    return r;
}
