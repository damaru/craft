/* RV_BINARY.
 *
 * Integers wrap through chelp_wrap / chelp_neg, division and remainder go
 * through the trapping chelp_div helper, shifts through chelp_shift
 * (requirement 4); floats use the C operator; comparisons yield `bool`;
 * pointer comparisons compare the C pointers. Value-position `&&`/`||` are
 * lowered by the SIR builder to switches and rarely reach here; they still
 * have a C form. */

#include <inttypes.h>

#include "ct/value.h"
#include "lower/emit_int.h"

#include "syntax/ast.h"

static const CInt *rv_cint(Emit *e, IntKind k) {
    const CInt *ci = cint_get(cw_model(e->cw), k);

    if (ci)
        return ci;
    {
        static LayoutModel host;
        static bool live;

        if (!live) {
            TargetCfg cfg;

            tcfg_host(&cfg);
            layout_model_from(&cfg, &host);
            live = true;
        }
        return cint_get(&host, k);
    }
}

static bool sir_const_int(const SirOperand *o, bool *neg, uint64_t *mag) {
    const CtVal *k;

    if (!o || lv_operand_kind(o) != SO_CONST)
        return false;
    k = lv_operand_const(o);
    if (!k || k->k != CV_INT)
        return false;
    if (k->sgn && k->as.i < 0) {
        *neg = true;
        *mag = (uint64_t)(-(k->as.i + 1)) + 1u;
    } else {
        *neg = false;
        *mag = (uint64_t)k->as.i;
    }
    return true;
}

static const char *ctype_or(Emit *e, const Type *t, const char *fallback) {
    const char *ct;

    if (!t)
        return fallback;
    ct = em_type_name(e, t);
    return ct ? ct : fallback;
}

static const char *int_kind_text(Emit *e, const Type *rt, const Type *t0,
                                 const Type *t1, IntKind *out) {
    IntKind k = em_int_kind(rt);

    if (k == IK_COUNT)
        k = em_int_kind(t0);
    if (k == IK_COUNT)
        k = em_int_kind(t1);
    *out = k;
    if (k == IK_COUNT)
        return ctype_or(e, rt ? rt : t0, "int");
    return NULL;
}

const char *emit_binop_expr(Emit *e, const Type *rt, const Type *t0,
                            const Type *t1, uint8_t op, const char *l,
                            const char *r, const SirOperand *o0,
                            const SirOperand *o1, bool bare_bool) {
    const char *expr = NULL;

    if (!e || !l || !r)
        return NULL;
    (void)o0;
    switch (op) {
    case BIN_ADD:
    case BIN_SUB:
    case BIN_MUL: {
        char c = op == BIN_ADD ? '+' : (op == BIN_SUB ? '-' : '*');

        if (em_is_float(t0) || em_is_float(t1) || em_is_float(rt)) {
            const char *ct = ctype_or(e, rt ? rt : t0, "double");

            expr = em_fmt(e, "((%s)((%s) %c (%s)))", ct, l, c, r);
        } else if (em_is_ptr(t0) || em_is_ptr(rt)) {
            const char *ct = ctype_or(e, rt, "void *");

            expr = em_fmt(e, "((%s)((%s) %c (%s)))", ct, l, c, r);
        } else {
            IntKind ik = IK_COUNT;
            const char *fallback = int_kind_text(e, rt, t0, t1, &ik);

            if (ik != IK_COUNT)
                expr = chelp_wrap(e->cw, ik, c, l, r);
            else
                expr = em_fmt(e, "((%s)((%s) %c (%s)))", fallback, l, c, r);
        }
        break;
    }
    case BIN_DIV:
    case BIN_REM: {
        bool rem = op == BIN_REM;

        if (em_is_float(t0)) {
            expr = em_fmt(e, "((%s)((%s) %c (%s)))",
                          ctype_or(e, rt ? rt : t0, "double"), l,
                          rem ? '%' : '/', r);
        } else {
            IntKind ik = IK_COUNT;
            const char *fallback = int_kind_text(e, rt, t0, t1, &ik);
            const CInt *ci = ik != IK_COUNT ? rv_cint(e, ik) : NULL;
            bool neg = false;
            uint64_t mag = 0;

            /* A nonzero constant divisor never traps except signed MIN / -1.
               Emit the ordinary C operator so the host compiler can fold it. */
            if (ci && sir_const_int(o1, &neg, &mag) && mag != 0 &&
                !(ci->is_signed && neg && mag == 1)) {
                expr = em_fmt(e, "((%s)((%s) %c (%s)))", ci->ctype, l,
                              rem ? '%' : '/', r);
            } else {
                const char *fn = ik != IK_COUNT ? chelp_div(e->cw, ik, rem) : NULL;

                if (fn) {
                    unsigned line = 1, col = 1;

                    em_line_col(e, &line, &col);
                    expr = em_fmt(e, "%s(%s, %s, %s, %uu, %uu)", fn, l, r,
                                  em_file(e), line, col);
                } else {
                    expr = em_fmt(e, "((%s)((%s) %c (%s)))", fallback, l,
                                  rem ? '%' : '/', r);
                }
            }
        }
        break;
    }
    case BIN_SHL:
    case BIN_SHR: {
        bool left = op == BIN_SHL;
        IntKind kv = em_int_kind(t0), kc = em_int_kind(t1);
        const CInt *cv = kv != IK_COUNT ? rv_cint(e, kv) : NULL;
        bool neg = false;
        uint64_t mag = 0;
        const char *fn = NULL;

        /* A constant shift count known to be below the width cannot trap.
           Keep the arithmetic-right-shift helper for signed values because
           its expression must not duplicate the left operand. */
        if (cv && sir_const_int(o1, &neg, &mag) && !neg &&
            mag < (uint64_t)cv->bits && (left || !cv->is_signed)) {
            expr = em_fmt(e, "((%s)((%s)(%s) %s %" PRIu64 "))",
                          cv->ctype, cv->wide, l, left ? "<<" : ">>", mag);
        } else {
            fn = (kv != IK_COUNT && kc != IK_COUNT)
                     ? chelp_shift(e->cw, kv, kc, left)
                     : NULL;
            if (fn) {
                unsigned line = 1, col = 1;

                em_line_col(e, &line, &col);
                expr = em_fmt(e, "%s(%s, %s, %s, %uu, %uu)", fn, l, r,
                              em_file(e), line, col);
            } else {
                expr = em_fmt(e, "((%s)((%s) %s (%s)))",
                              ctype_or(e, rt ? rt : t0, "int"), l,
                              left ? "<<" : ">>", r);
            }
        }
        break;
    }
    case BIN_BITAND:
    case BIN_BITXOR:
    case BIN_BITOR: {
        char c = op == BIN_BITAND ? '&' : (op == BIN_BITXOR ? '^' : '|');

        expr = em_fmt(e, "((%s)((%s) %c (%s)))",
                      ctype_or(e, rt ? rt : t0, "int"), l, c, r);
        break;
    }
    case BIN_LT:
    case BIN_LE:
    case BIN_GT:
    case BIN_GE:
    case BIN_EQ:
    case BIN_NE: {
        static const char *const cop[] = { "<", "<=", ">", ">=", "==", "!=" };
        const char *ct = ctype_or(e, rt, "bool");
        const char *cl = (t0 && (t0->kind == TY_REF || t0->kind == TY_MUT))
                             ? em_fmt(e, "(*(%s))", l) : l;
        const char *cr = (t1 && (t1->kind == TY_REF || t1->kind == TY_MUT))
                             ? em_fmt(e, "(*(%s))", r) : r;

        if (bare_bool)
            expr = em_fmt(e, "((%s) %s (%s))", cl, cop[op - BIN_LT], cr);
        else
            expr = em_fmt(e, "((%s)((%s) %s (%s)))", ct, cl,
                          cop[op - BIN_LT], cr);
        break;
    }
    case BIN_LAND:
    case BIN_LOR: {
        const char *ct = ctype_or(e, rt, "bool");

        if (bare_bool)
            expr = em_fmt(e, "((%s) %s (%s))", l,
                          op == BIN_LAND ? "&&" : "||", r);
        else
            expr = em_fmt(e, "((%s)((%s) %s (%s)))", ct, l,
                          op == BIN_LAND ? "&&" : "||", r);
        break;
    }
    default:
        return NULL;
    }
    return expr;
}

bool emit_rv_arith(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirOperand *o0, *o1;
    const Type *rt, *t0, *t1;
    const char *l, *r, *expr;
    const char *dname;
    uint8_t op;

    if (!e || !dst || !rv)
        return false;
    o0 = lv_rvalue_op(rv, 0);
    o1 = lv_rvalue_op(rv, 1);
    if (!o0 || !o1)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    t0 = em_ty(e, (const Type *)lv_operand_ty(o0));
    t1 = em_ty(e, (const Type *)lv_operand_ty(o1));
    l = emit_operand_text(e, o0);
    r = emit_operand_text(e, o1);
    op = lv_rvalue_sub(rv);
    dname = emit_place_text(e, dst);
    expr = emit_binop_expr(e, rt, t0, t1, op, l, r, o0, o1, false);
    if (!expr)
        return false;
    em_printf(e, "%s = %s;", dname, expr);
    return true;
}
