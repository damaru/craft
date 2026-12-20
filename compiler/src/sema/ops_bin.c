#include "sema/tc.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sugar.h"
#include "syntax/ast.h"

/* M3b B16: infix `+ - * / %`, `& | ^`, `<< >>`, comparisons and `&&`/`||`
   (language.md §7.1, Requirement 20).  Both operands of one type: literals
   adopt the other operand's type, but nothing else converts.  The result of
   an arithmetic, bitwise or shift operator is its operand type; a comparison
   and `&&`/`||` give `bool`.  Pointer arithmetic on `ptr(T)` keeps the pointer
   type and is flagged for M5's unsafe check.  A literal zero divisor and
   `MIN / -1` with literal operands are E300 at compile time. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool int_var(const Type *t) {
    return t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT;
}

static bool float_var(const Type *t) {
    return t && t->kind == TY_VAR && t->var && t->var->vk == VK_FLOAT;
}

static bool int_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t) || int_var(t);
}

static bool float_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_float(t) || float_var(t);
}

static bool numeric_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_numeric(t) || int_var(t) || float_var(t);
}

static bool is_vec_or_mask(const Type *t) {
    return t && (t->kind == TY_VEC || t->kind == TY_MASK);
}

static bool is_lit(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT: case HX_FLOAT: case HX_CHAR: case HX_BOOL:
    case HX_STR: case HX_NULL: case HX_DURATION:
        return true;
    case HX_UNARY:
        return e->op == UN_NEG && e->a &&
               (e->a->kind == HX_INT || e->a->kind == HX_FLOAT);
    default:
        return false;
    }
}

/* Q205: an expression built only from integer literals and `const`
   parameters is a compile-time integer constant available at every width; it
   adopts its partner's type like a literal (unlike a run-time variable). */
static bool is_const_int_expr(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def && e->def->kind == DK_CPARAM;
    case HX_UNARY:
        return (e->op == UN_NEG || e->op == UN_NOT || e->op == UN_BITNOT) &&
               is_const_int_expr(e->a);
    case HX_BINARY:
        switch (e->op) {
        case BIN_ADD: case BIN_SUB: case BIN_MUL: case BIN_DIV: case BIN_REM:
        case BIN_BITAND: case BIN_BITXOR: case BIN_BITOR: case BIN_SHL: case BIN_SHR:
            return is_const_int_expr(e->a) && is_const_int_expr(e->b);
        default:
            return false;
        }
    default:
        return false;
    }
}

static const char *bin_name(uint32_t op) {
    switch (op) {
    case BIN_ADD: return "+";
    case BIN_SUB: return "-";
    case BIN_MUL: return "*";
    case BIN_DIV: return "/";
    case BIN_REM: return "%";
    case BIN_SHL: return "<<";
    case BIN_SHR: return ">>";
    case BIN_BITAND: return "&";
    case BIN_BITXOR: return "^";
    case BIN_BITOR: return "|";
    case BIN_LT: return "<";
    case BIN_LE: return "<=";
    case BIN_GT: return ">";
    case BIN_GE: return ">=";
    case BIN_EQ: return "==";
    case BIN_NE: return "!=";
    case BIN_LAND: return "&&";
    case BIN_LOR: return "||";
    default: return "?";
    }
}

static bool is_cmp(uint32_t op) {
    switch (op) {
    case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE: case BIN_EQ: case BIN_NE:
        return true;
    default:
        return false;
    }
}

static bool is_shift(uint32_t op) {
    return op == BIN_SHL || op == BIN_SHR;
}

static bool is_logic(uint32_t op) {
    return op == BIN_LAND || op == BIN_LOR;
}

/* ISS-212: the kind of a still-untyped literal variable (1 int, 2 float), and
   of a concrete numeric primitive.  A binary operator that requires one type
   for both operands cannot unify an integer literal with a float literal: no
   type is both, and §4.8 has no implicit conversion between the two.  Do not
   let tc_unify report that as an E300 between '+' and two anonymous `?0`/`?1`
   variables; the literal is the thing whose type cannot be inferred, so that
   is the position E311 names (type-inference.md §6 rule 3's "annotate it"). */
static int lit_var_kind(const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind != TY_VAR || !t->var)
        return 0;
    if (t->var->vk == VK_INT)
        return 1;
    if (t->var->vk == VK_FLOAT)
        return 2;
    return 0;
}

static int num_prim_kind(const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind != TY_PRIM)
        return 0;
    if (ty_is_int(t))
        return 1;
    if (ty_is_float(t))
        return 2;
    return 0;
}

/* Report the mixed-kind literal conflict at the literal operand, if this
   binary has one.  Returns true when E311 was reported. */
static bool mixed_lit_operand(Tc *tc, HirExpr *e, const Type *l,
                              const Type *r) {
    int lk = lit_var_kind(l), rk = lit_var_kind(r);
    int ln = lk ? lk : num_prim_kind(l);
    int rn = rk ? rk : num_prim_kind(r);
    const HirExpr *at;
    int kind;

    if (is_shift(e->op) || is_logic(e->op))
        return false;
    if (!ln || !rn || ln == rn || !(lk || rk))
        return false;
    if (rk) {
        at = e->b;
        kind = rk;
    } else {
        at = e->a;
        kind = lk;
    }
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, at->pos, E_311,
                  "cannot infer the type of this %s literal in '%s': both "
                  "operands must have one numeric type; add a type annotation",
                  kind == 1 ? "integer" : "float", bin_name(e->op)) != NULL;
}

static const Type *check_hint(Tc *tc, HirExpr *e, const Type *hint) {
    Expect ex = { hint, CX_VALUE };

    return check_expr(tc, e, hint ? &ex : NULL);
}

static const Type *bad_type(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    char ls[192], rs[192];

    ty_str_buf(tc->tctx, ty_prune(l), ls, sizeof ls);
    ty_str_buf(tc->tctx, ty_prune(r), rs, sizeof rs);
    return e->ty = tc_err(tc, e->pos, E_300,
                          "operator '%s' is not defined for '%s' and '%s'",
                          bin_name(e->op), ls, rs);
}

static const Type *mismatched(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    char ls[192], rs[192];

    ty_str_buf(tc->tctx, ty_prune(l), ls, sizeof ls);
    ty_str_buf(tc->tctx, ty_prune(r), rs, sizeof rs);
    return e->ty = tc_err(tc, e->pos, E_300,
                          "operands of '%s' have different types: '%s' and '%s'",
                          bin_name(e->op), ls, rs);
}

/* The one-type rule.  With an Infer, unification reports E300 and binds a
   literal variable to its partner; without one, compare shapes. */
static bool same_type(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    const Type *lt = ty_prune(l), *rt = ty_prune(r);

    if (!lt || !rt)
        return false;
    if (tc->infer)
        return tc_unify(tc, l, r,
                        (InferOrigin){ e->pos, bin_name(e->op) });
    return lt->shape == rt->shape;
}

static bool unify_operands(Tc *tc, HirExpr *e, const Type *l, const Type *r,
                           const Type **out) {
    if (!same_type(tc, e, l, r)) {
        if (tc->infer)
            e->ty = ty_err(tc->tctx);
        else
            mismatched(tc, e, l, r);
        return false;
    }
    *out = ty_prune(l);
    return true;
}

/* ---- compile-time divisor checks ---- */

typedef struct IntLit {
    uint64_t mag;
    bool neg;
} IntLit;

static bool int_lit(const HirExpr *e, IntLit *v) {
    if (!e)
        return false;
    if (e->kind == HX_INT && !e->lit.u.i.overflow) {
        v->mag = e->lit.u.i.mag;
        v->neg = false;
        return true;
    }
    if (e->kind == HX_UNARY && e->op == UN_NEG && e->a &&
        e->a->kind == HX_INT && !e->a->lit.u.i.overflow) {
        v->mag = e->a->lit.u.i.mag;
        v->neg = true;
        return true;
    }
    return false;
}

static bool is_zero_lit(const HirExpr *e) {
    IntLit v;

    return int_lit(e, &v) && v.mag == 0;
}

/* The effective primitive of an integer result: a literal's unresolved
   variable stands for i32, its default after inference. */
static bool int_prim_of(const Type *t, PrimKind *out) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_PRIM && ty_is_int(t)) {
        *out = (PrimKind)t->prim;
        return true;
    }
    if (int_var(t)) {
        *out = P_I32;
        return true;
    }
    return false;
}

/* MIN / -1 and MIN % -1 with both operands literal, for a signed type. */
static bool min_over_neg1(const Type *ty, const HirExpr *l, const HirExpr *r) {
    IntLit a, b;
    PrimKind p;
    unsigned bits;
    uint64_t minmag;

    if (!int_prim_of(ty, &p) || !prim_is_signed(p))
        return false;
    if (!int_lit(l, &a) || !int_lit(r, &b))
        return false;
    bits = prim_bits_min(p);
    if (bits == 0 || bits > 64)
        return false;
    minmag = bits == 64 ? (1ULL << 63) : (1ULL << (bits - 1));
    return a.neg && a.mag == minmag && b.neg && b.mag == 1;
}

/* ---- operator classes ---- */

static const Type *bad_bool(Tc *tc, HirExpr *e, HirExpr *operand, const Type *t) {
    char ts[192];

    ty_str_buf(tc->tctx, ty_prune(t), ts, sizeof ts);
    return e->ty = tc_err(tc, operand ? operand->pos : e->pos, E_300,
                          "operand of '%s' must be bool, found '%s'",
                          bin_name(e->op), ts);
}

static const Type *logic_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    if (!ty_is_prim(ty_prune(l), P_BOOL))
        return bad_bool(tc, e, e->a, l);
    if (!ty_is_prim(ty_prune(r), P_BOOL))
        return bad_bool(tc, e, e->b, r);
    return e->ty = ty_prim(tc->tctx, P_BOOL);
}

/* A pointee type of known size (§7.3): `ptr(void)` and a pointer to a
   function type are not valid pointer-arithmetic operands (E300); `const(T)`
   is peeled first. */
static bool ptr_pointee_sized(const Type *ptr) {
    const Type *el = ptr ? ty_prune(ptr->elem) : NULL;

    if (el && el->kind == TY_CONST)
        el = ty_prune(el->elem);
    if (!el)
        return false;
    if (el->kind == TY_FN)
        return false;
    return !(el->kind == TY_PRIM && el->prim == P_VOID);
}

static const Type *arith_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    const Type *lt = ty_prune(l), *res;

    if (lt && lt->kind == TY_PTR) {
        const Type *rt = ty_prune(r);

        if ((e->op == BIN_ADD || e->op == BIN_SUB) && int_like(r)) {
            if (!ptr_pointee_sized(lt)) {
                char ts[192];

                ty_str_buf(tc->tctx, lt, ts, sizeof ts);
                return e->ty = tc_err(tc, e->pos, E_300,
                                      "pointer arithmetic requires a pointee "
                                      "type of known size, found '%s'", ts);
            }
            e->flags2 |= F2_NEEDS_UNSAFE;
            return e->ty = l;
        }
        if (e->op == BIN_SUB && rt && rt->kind == TY_PTR) {
            if (!ptr_pointee_sized(lt)) {
                char ts[192];

                ty_str_buf(tc->tctx, lt, ts, sizeof ts);
                return e->ty = tc_err(tc, e->pos, E_300,
                                      "pointer arithmetic requires a pointee "
                                      "type of known size, found '%s'", ts);
            }
            if (!unify_operands(tc, e, l, r, &res))
                return e->ty;
            e->flags2 |= F2_NEEDS_UNSAFE;
            return e->ty = ty_prim(tc->tctx, P_ISIZE);
        }
        return bad_type(tc, e, l, r);
    }
    {
        const Type *rt = ty_prune(r);

        if (e->op == BIN_ADD && rt && rt->kind == TY_PTR && int_like(l)) {
            if (!ptr_pointee_sized(rt)) {
                char ts[192];

                ty_str_buf(tc->tctx, rt, ts, sizeof ts);
                return e->ty = tc_err(tc, e->pos, E_300,
                                      "pointer arithmetic requires a pointee "
                                      "type of known size, found '%s'", ts);
            }
            e->flags2 |= F2_NEEDS_UNSAFE;
            return e->ty = r;
        }
    }
    if (!unify_operands(tc, e, l, r, &res))
        return e->ty;
    if (!numeric_like(res) || (e->op == BIN_REM && !int_like(res))) {
        /* A free scheme variable of a private inferred function has no
           numeric type yet: the operator becomes the requirement call
           `Add.add(&a, &b)` (or Sub..Rem) so scheme.c infers `Add(T)` as a
           `where` constraint (type-inference.md §5, ISS-675 #5).  A concrete
           operand that is not numeric is still E300. */
        const Type *pr = ty_prune(res);

        if (pr && pr->kind == TY_VAR && pr->var && !pr->var->bound &&
            pr->var->scheme) {
            const Type *rt = req_binop_call(tc, e, res);

            if (rt)
                return e->ty = rt;
        }
        return bad_type(tc, e, l, r);
    }
    if ((e->op == BIN_DIV || e->op == BIN_REM) && !float_like(res)) {
        if (is_zero_lit(e->b))
            return e->ty = tc_err(tc, e->b->pos, E_300,
                                  "%s by a constant zero",
                                  e->op == BIN_DIV ? "division" : "remainder");
        if (min_over_neg1(res, e->a, e->b)) {
            char ts[64];

            ty_str_buf(tc->tctx, res, ts, sizeof ts);
            return e->ty = tc_err(tc, e->pos, E_300,
                                  "%s overflows '%s' (constant operands)",
                                  e->op == BIN_DIV ? "MIN / -1" : "MIN % -1", ts);
        }
    }
    return e->ty = res;
}

static const Type *bit_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    const Type *res;

    if (!unify_operands(tc, e, l, r, &res))
        return e->ty;
    if (!int_like(res))
        return bad_type(tc, e, l, r);
    return e->ty = res;
}

static const Type *shift_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    char ts[192];

    if (!int_like(l))
        return bad_type(tc, e, l, r);
    if (!int_like(r)) {
        ty_str_buf(tc->tctx, ty_prune(r), ts, sizeof ts);
        return e->ty = tc_err(tc, e->b->pos, E_300,
                              "shift count of '%s' must be an integer, found '%s'",
                              bin_name(e->op), ts);
    }
    return e->ty = l;
}

const Type *check_binary(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *l, *r, *d, *hint;

    if (!tc || !e)
        return NULL;
    if (!e->a || !e->b)
        return e->ty = tc_err(tc, e->pos, E_399,
                              "binary operator without both operands");

    if (is_logic(e->op))
        hint = ty_prim(tc->tctx, P_BOOL);
    else if (is_cmp(e->op))
        hint = NULL;
    else
        hint = ex ? ex->ty : NULL;

    /* A literal (or a constant expression over `const` parameters) adopts
       the other operand's type; the shift count takes no expectation, because
       it need not match the left operand. */
    {
        bool lf = is_lit(e->a) || is_const_int_expr(e->a);
        bool rf = is_lit(e->b) || is_const_int_expr(e->b);

        if (lf && !rf) {
            r = check_hint(tc, e->b, hint);
            l = check_hint(tc, e->a, r);
        } else {
            l = check_hint(tc, e->a, hint);
            r = check_hint(tc, e->b, is_shift(e->op) ? NULL : l);
        }
    }
    if (!l || !r)
        return e->ty = tc_err(tc, e->pos, E_399, "binary operand without a type");
    if (has_err(l) || has_err(r))
        return e->ty = ty_err(tc->tctx);
    if (mixed_lit_operand(tc, e, l, r))
        return e->ty;

    if (tc->dyn && tc->dyn->binary) {
        d = tc->dyn->binary(tc->dyn->self, tc, e, l, r);
        if (d)
            return e->ty = d;
    }

    if (is_vec_or_mask(ty_prune(l)) || is_vec_or_mask(ty_prune(r))) {
        d = tc_vec_binop(tc, e, l, r);
        return e->ty = d ? d : ty_err(tc->tctx);
    }

    d = tc_param_route(tc, e, PU_BINARY, l);
    if (d)
        return e->ty = d;
    d = tc_param_route(tc, e, PU_BINARY, r);
    if (d)
        return e->ty = d;

    if (is_logic(e->op))
        return logic_bin(tc, e, l, r);
    if (is_cmp(e->op))
        return check_compare(tc, e, ex);
    if (is_shift(e->op))
        return shift_bin(tc, e, l, r);
    switch (e->op) {
    case BIN_BITAND: case BIN_BITXOR: case BIN_BITOR:
        return bit_bin(tc, e, l, r);
    case BIN_ADD: case BIN_SUB: case BIN_MUL: case BIN_DIV: case BIN_REM:
        return arith_bin(tc, e, l, r);
    default:
        return e->ty = tc_err(tc, e->pos, E_399,
                              "unexpected binary operator %u", e->op);
    }
}
