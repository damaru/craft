/* M6c1 c21: RV_UNARY (`-`, `!`, `~`).
 *
 * Integer negation and bitwise not wrap through chelp_neg / chelp_not so no
 * C signed overflow or int-promotion effect occurs (requirement 4); float
 * negation is the C unary minus; logical not yields `bool`. */

#include "lower/emit_int.h"

#include "syntax/ast.h"

const char *emit_unop_expr(Emit *e, const Type *rt, const Type *t0,
                           uint8_t op, const char *x, bool bare_bool) {
    const char *expr = NULL;

    if (!e || !x)
        return NULL;
    switch (op) {
    case UN_NEG:
        if (em_is_float(t0) || em_is_float(rt)) {
            const char *ct = em_type_name(e, rt ? rt : t0);

            expr = em_fmt(e, "(-(%s))", x);
            if (ct)
                expr = em_fmt(e, "((%s)%s)", ct, expr);
        } else {
            IntKind ik = em_int_kind(rt);

            if (ik == IK_COUNT)
                ik = em_int_kind(t0);
            if (ik != IK_COUNT) {
                expr = chelp_neg(e->cw, ik, x);
            } else {
                const char *ct = rt ? em_type_name(e, rt) : NULL;

                expr = em_fmt(e, "((%s)(-(%s)))", ct ? ct : "int", x);
            }
        }
        break;
    case UN_NOT: {
        const char *ct = rt ? em_type_name(e, rt) : NULL;

        if (bare_bool)
            expr = em_fmt(e, "(!(%s))", x);
        else
            expr = em_fmt(e, "((%s)(!(%s)))", ct ? ct : "bool", x);
        break;
    }
    case UN_BITNOT: {
        IntKind ik = em_int_kind(rt);

        if (ik == IK_COUNT)
            ik = em_int_kind(t0);
        if (ik != IK_COUNT) {
            expr = chelp_not(e->cw, ik, x);
        } else {
            const char *ct = rt ? em_type_name(e, rt) : NULL;

            expr = em_fmt(e, "((%s)(~(%s)))", ct ? ct : "int", x);
        }
        break;
    }
    default:
        return NULL;
    }
    return expr;
}

bool emit_rv_unop(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirOperand *o;
    const Type *rt, *t0;
    const char *x, *expr;
    uint8_t op;

    if (!e || !dst || !rv)
        return false;
    o = lv_rvalue_op(rv, 0);
    if (!o)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    t0 = em_ty(e, (const Type *)lv_operand_ty(o));
    x = emit_operand_text(e, o);
    op = lv_rvalue_sub(rv);
    expr = emit_unop_expr(e, rt, t0, op, x, false);
    if (!expr)
        return false;
    em_printf(e, "%s = %s;", emit_place_text(e, dst), expr);
    return true;
}
