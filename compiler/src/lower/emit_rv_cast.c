/* M6c1 c22: RV_CAST (`as`, spec 4.8).
 *
 * Integer/char conversions follow the exactness table of chelp_cast_int; a
 * float-to-integer conversion traps on NaN and out-of-range values through
 * chelp_f2i (Q34); float width changes are C casts; a borrow-to-raw or
 * raw-to-borrow conversion is the pointer cast of the same representation;
 * and reading a payload enum as an integer reads its `tag` member (Q200,
 * the discriminant the written variant carries). */

#include "lower/emit_int.h"
#include "lower/vtable.h"

static const char *cast_operand_text(Emit *e, const SirOperand *o, bool tag) {
    if (tag && o && (lv_operand_kind(o) == SO_COPY ||
                     lv_operand_kind(o) == SO_MOVE))
        return em_fmt(e, "(%s).tag", emit_place_text(e, lv_operand_place(o)));
    return emit_operand_text(e, o);
}

bool emit_rv_cast(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirOperand *o;
    const Type *to, *from;
    const char *x, *expr = NULL, *ct;
    uint8_t sub;

    if (!e || !dst || !rv)
        return false;
    o = lv_rvalue_op(rv, 0);
    if (!o)
        return false;
    to = em_ty(e, lv_rvalue_ty(rv));
    from = em_ty(e, (const Type *)lv_operand_ty(o));
    sub = lv_rvalue_sub(rv);
    if (sub == SCK_DYN)
        return emit_dyn_coerce(e, dst, rv);
    ct = to ? em_type_name(e, to) : NULL;
    if (sub == SCK_NUMERIC) {

        bool from_payload_enum = from && from->kind == TY_ADT &&
                                 !em_is_plain_enum(e, from);
        bool to_int = em_is_int(to), from_int = em_is_int(from);
        bool to_float = em_is_float(to), from_float = em_is_float(from);
        bool to_bool = em_is_bool(to), from_bool = em_is_bool(from);

        x = cast_operand_text(e, o, from_payload_enum);
        if (to_bool) {
            expr = em_fmt(e, "((%s)((%s) != 0))", ct ? ct : "bool", x);
        } else if (from_bool) {
            expr = em_fmt(e, "((%s)((%s) ? 1 : 0))", ct ? ct : "int", x);
        } else if (from_float && (to_int || (to && to->kind == TY_PRIM &&
                                             (PrimKind)to->prim == P_CHAR))) {
            IntKind tk = em_int_kind(to);
            const char *fn = tk != IK_COUNT ? chelp_f2i(e->cw, tk, em_is_f32(from))
                                            : NULL;

            if (fn) {
                unsigned line = 1, col = 1;

                em_line_col(e, &line, &col);
                expr = em_fmt(e, "%s(%s, %s, %uu, %uu)", fn, x, em_file(e),
                              line, col);
            } else {
                expr = em_fmt(e, "((%s)(%s))", ct ? ct : "int", x);
            }
        } else if ((from_int || from_bool) && to_float) {
            expr = em_fmt(e, "((%s)(%s))", ct ? ct : "double", x);
        } else if (from_float && to_float) {
            expr = em_fmt(e, "((%s)(%s))", ct ? ct : "double", x);
        } else if (from_int && to_int) {
            IntKind fk = em_int_kind(from), tk = em_int_kind(to);
            const char *fn = (fk != IK_COUNT && tk != IK_COUNT)
                                 ? chelp_cast_int(e->cw, fk, tk)
                                 : NULL;

            if (fn) {
                unsigned line = 1, col = 1;

                em_line_col(e, &line, &col);
                expr = em_fmt(e, "%s(%s, %s, %uu, %uu)", fn, x, em_file(e),
                              line, col);
            } else {
                expr = em_fmt(e, "((%s)(%s))", ct ? ct : "int", x);
            }
        } else {
            /* enum <-> integer, enum <-> enum: the C cast carries the
               discriminant; a payload enum already handed its tag above. */
            expr = em_fmt(e, "((%s)(%s))", ct ? ct : "int", x);
        }
    } else {
        x = emit_operand_text(e, o);
        if (!ct)
            return false;
        if (from && to &&
            ((from->kind == TY_FN &&
              (to->kind == TY_FN || to->kind == TY_PTR || em_is_int(to))) ||
             (to->kind == TY_FN && (from->kind == TY_PTR || em_is_int(from))))) {
            cw_include(e->cw, "stdint.h", true);
            expr = em_fmt(e, "((%s)(uintptr_t)(%s))", ct, x);
        } else {
            expr = em_fmt(e, "((%s)(%s))", ct, x);
        }
    }
    if (!expr)
        return false;
    em_printf(e, "%s = %s;", emit_place_text(e, dst), expr);
    return true;
}
