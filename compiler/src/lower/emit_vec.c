#include "lower/emit_int.h"
#include "lower/mono.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "base/strbuf.h"
#include "lower/cconst.h"
#include "lower/chelp.h"
#include "syntax/ast.h"

/* c33: lane-wise SIR vector/mask operations (Q202, Requirement 43).  In
   portable mode both operands and results are the struct types of
   ctype_vec.c and the operation is an element loop.  In vector_size mode
   float add/sub/mul/div, bitwise operations and float/integer unary
   operations use native vector operators (float division has no trap
   semantics); integer division/remainder and shifts stay in the checked
   per-lane form (their trap semantics must match portable).  A comparison
   emits one native vector comparison and converts its signed-lane result to
   the portable byte mask with __builtin_convertvector where the lane count
   allows a byte vector, else a simple extraction loop.  Every lane keeps its
   own IEEE operation order; nothing reassociates. */

static const Type *mono_t(Emit *e, const Type *t) {
    if (e && e->mono && t)
        t = mono_ty(e->mono, t);
    return t;
}

static uint32_t lanes_of(const Type *t) {
    if (!t || !t->len || t->len->k != CONST_VAL)
        return 0;
    return (uint32_t)t->len->val;
}

static IntKind int_kind_of(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return IK_COUNT;
    switch ((PrimKind)t->prim) {
    case P_I8: return IK_I8;
    case P_I16: return IK_I16;
    case P_I32: return IK_I32;
    case P_I64: return IK_I64;
    case P_U8: return IK_U8;
    case P_U16: return IK_U16;
    case P_U32: return IK_U32;
    case P_U64: return IK_U64;
    case P_USIZE: return IK_USIZE;
    case P_ISIZE: return IK_ISIZE;
    case P_CHAR: return IK_CHAR;
    case P_C_CHAR: return IK_C_CHAR;
    case P_C_SCHAR: return IK_C_SCHAR;
    case P_C_UCHAR: return IK_C_UCHAR;
    case P_C_SHORT: return IK_C_SHORT;
    case P_C_USHORT: return IK_C_USHORT;
    case P_C_INT: return IK_C_INT;
    case P_C_UINT: return IK_C_UINT;
    case P_C_LONG: return IK_C_LONG;
    case P_C_ULONG: return IK_C_ULONG;
    case P_C_LLONG: return IK_C_LLONG;
    case P_C_ULLONG: return IK_C_ULLONG;
    case P_C_SSIZE: return IK_C_SSIZE;
    default: return IK_COUNT;
    }
}

static const char *fmt_a(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    int n;
    char *out;
    Arena *a = e && e->a ? e->a : (e && e->cw ? cw_arena(e->cw) : NULL);

    if (!a)
        return NULL;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return NULL;
    }
    out = arena_alloc(a, (size_t)n + 1);
    vsnprintf(out, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return out;
}

static const char *bin_op_str(uint32_t op) {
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
    default: return NULL;
    }
}

static bool is_cmp_op(uint32_t op) {
    return op == BIN_LT || op == BIN_LE || op == BIN_GT || op == BIN_GE ||
           op == BIN_EQ || op == BIN_NE;
}

static const char *lane_text(Emit *e, const SirOperand *o, const char *idx,
                             bool vec_mode, bool struct_mask) {
    const char *ex = emitx_operand(e, o);
    const Type *t = o ? mono_t(e, lv_operand_ty(o)) : NULL;

    if (!ex)
        return "0";
    if (!t)
        return ex;
    if (struct_mask || !vec_mode) {
        if (t->kind == TY_VEC || t->kind == TY_MASK)
            return fmt_a(e, "((%s).lane[%s])", ex, idx);
        return ex;
    }
    if (t->kind == TY_VEC || t->kind == TY_MASK)
        return fmt_a(e, "((%s)[%s])", ex, idx);
    return ex;
}

static const char *loc_file(Emit *e, Pos p, unsigned *line, unsigned *col) {
    const char *file = NULL;

    if (e && e->cw) {
        cw_pos_loc(e->cw, p, &file, line, col);
        if (!file)
            file = "";
        return cstr_bytes(e->cw, (const uint8_t *)file, strlen(file));
    }
    *line = 1;
    *col = 1;
    return "\"\"";
}

static const char *int_bin_expr(Emit *e, uint32_t op, IntKind ik, IntKind ck,
                                const char *l, const char *r, Pos pos) {
    unsigned line = 1, col = 1;
    const char *fl;

    if (op == BIN_ADD || op == BIN_SUB || op == BIN_MUL) {
        char ch = op == BIN_ADD ? '+' : op == BIN_SUB ? '-' : '*';

        return chelp_wrap(e->cw, ik, ch, l, r);
    }
    if (op == BIN_DIV || op == BIN_REM) {
        const char *h = chelp_div(e->cw, ik, op == BIN_REM);

        if (!h)
            return NULL;
        fl = loc_file(e, pos, &line, &col);
        return fmt_a(e, "%s(%s, %s, %s, %u, %u)", h, l, r, fl, line, col);
    }
    if (op == BIN_SHL || op == BIN_SHR) {
        const char *h = chelp_shift(e->cw, ik, ck == IK_COUNT ? ik : ck,
                                    op == BIN_SHL);

        if (!h)
            return NULL;
        fl = loc_file(e, pos, &line, &col);
        return fmt_a(e, "%s(%s, %s, %s, %u, %u)", h, l, r, fl, line, col);
    }
    return NULL;
}

/* The signed-byte vector used to extract a native comparison result into a
   portable byte mask.  One typedef per lane count, shared like vec types. */
static const char *mask_vec_type(Emit *e, uint32_t n) {
    Cw *w = e->cw;
    const char *name = fmt_a(e, "sc_vmask_%u", (unsigned)n);

    if (!name || n < 2 || n > 64)
        return NULL;
    if (cw_once_shared(w, name))
        cw_printf(w, CW_TYPES,
                  "typedef signed char %s __attribute__((vector_size(%u)));\n",
                  name, (unsigned)n);
    return name;
}

static const char *cmp_vec_emit(Emit *e, const char *d, const char *l,
                                const char *r, const char *opstr, uint32_t n) {
    Cw *w = e->cw;
    unsigned id = (unsigned)e->ntemp++;
    const char *mv = mask_vec_type(e, n);
    const char *vc, *vm;

    if (!mv)
        return NULL;
    cw_include(w, "string.h", true);
    cw_include(w, "stddef.h", true);
    vc = fmt_a(e, "sc_vc%u", id);
    vm = fmt_a(e, "sc_vm%u", id);
    if (!vc || !vm)
        return NULL;
    cw_printf(w, CW_FUNCS,
              "{\n    __typeof__(((%s) %s (%s))) %s = ((%s) %s (%s));\n",
              l, opstr, r, vc, l, opstr, r);
    cw_printf(w, CW_FUNCS,
              "    %s %s = __builtin_convertvector(%s, %s);\n",
              mv, vm, vc, mv);
    cw_printf(w, CW_FUNCS,
              "    memcpy(&(%s), &%s, %u);\n}\n",
              d, vm, (unsigned)n);
    return mv;
}

static bool emit_loop_vec(Emit *e, const SirPlace *dst, const SirRvalue *rv,
                          const Type *vty, uint32_t n, bool vec_mode,
                          bool is_cmp, const Type *res_ty) {
    Cw *w = e->cw;
    const char *d = emitx_place(e, dst);
    const Type *lane = vty ? vty->elem : NULL;
    const char *lane_ct = lane ? emitx_type(e, lane) : NULL;
    uint32_t op = rv->sub;
    uint32_t ni = (uint32_t)lv_rvalue_nops(rv);
    const SirOperand *a = ni > 0 ? lv_rvalue_op(rv, 0) : NULL;
    const SirOperand *b = ni > 1 ? lv_rvalue_op(rv, 1) : NULL;
    char iv[32];
    IntKind ik = int_kind_of(lane);
    IntKind ck = ik;
    Pos pos = e->body ? lv_body_pos(e->body) : (Pos){0, 0};

    snprintf(iv, sizeof iv, "sc_i%u", (unsigned)e->ntemp++);
    cw_include(w, "stddef.h", true);
    cw_include(w, "stdint.h", true);
    if (is_cmp) {
        const char *l, *r;
        const char *opstr = bin_op_str(op);

        if (!opstr)
            return false;
        if (vec_mode) {
            l = emitx_operand(e, a);
            r = emitx_operand(e, b);
            if (n == 1) {
                cw_printf(w, CW_FUNCS,
                          "(%s).lane[0] = (uint8_t)(((%s) %s (%s)) ? 0xFF : 0);\n",
                          d, l ? l : "0", opstr, r ? r : "0");
                return true;
            }
            if (cmp_vec_emit(e, d, l ? l : "0", r ? r : "0", opstr, n))
                return true;
        } else {
            l = lane_text(e, a, iv, vec_mode, false);
            r = lane_text(e, b, iv, vec_mode, false);
        }
        cw_printf(w, CW_FUNCS, "{\n    size_t %s;\n", iv);
        cw_printf(w, CW_FUNCS, "    for (%s = 0; %s < %u; %s++)\n",
                  iv, iv, (unsigned)n, iv);
        if (vec_mode)
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((((%s) %s (%s)))[%s] != 0) ? 0xFF : 0);\n",
                      d, iv, l ? l : "0", opstr, r ? r : "0", iv);
        else
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)((((%s) %s (%s)) != 0) ? 0xFF : 0);\n",
                      d, iv, l ? l : "0", opstr, r ? r : "0");
        cw_printf(w, CW_FUNCS, "}\n");
        (void)res_ty;
        return true;
    }
    if (ni == 1) {
        const char *l = lane_text(e, a, iv, vec_mode, false);
        uint32_t uop = rv->sub;
        const char *ex;

        cw_printf(w, CW_FUNCS, "{\n    size_t %s;\n", iv);
        cw_printf(w, CW_FUNCS, "    for (%s = 0; %s < %u; %s++)\n",
                  iv, iv, (unsigned)n, iv);
        if (lane && lane->kind == TY_PRIM && lane_ct) {
            if (uop == UN_NEG) {
                if (ik != IK_COUNT)
                    ex = chelp_neg(w, ik, l);
                else
                    ex = fmt_a(e, "(-(%s))", l);
            } else if (uop == UN_BITNOT) {
                if (ik != IK_COUNT)
                    ex = chelp_not(w, ik, l);
                else
                    ex = fmt_a(e, "(~(%s))", l);
            } else if (uop == UN_NOT) {
                ex = fmt_a(e, "((%s) ? 1 : 0)", l);
            } else {
                return false;
            }
        } else {
            return false;
        }
        cw_printf(w, CW_FUNCS, "        (%s).lane[%s] = %s(%s);\n",
                  d, iv, lane_ct ? lane_ct : "uint8_t", ex ? ex : "0");
        cw_printf(w, CW_FUNCS, "}\n");
        return true;
    }
    if (ni >= 2) {
        const char *l = lane_text(e, a, iv, vec_mode, false);
        const char *r = lane_text(e, b, iv, vec_mode, false);
        const Type *rt = b ? mono_t(e, lv_operand_ty(b)) : NULL;
        const char *opstr = bin_op_str(op);

        if (!opstr)
            return false;
        if (rt && (rt->kind == TY_VEC || rt->kind == TY_MASK)) {
            const Type *lrt = rt->kind == TY_VEC ? rt->elem : NULL;
            IntKind ck2 = int_kind_of(lrt);

            if (ck2 != IK_COUNT)
                ck = ck2;
        }
        cw_printf(w, CW_FUNCS, "{\n    size_t %s;\n", iv);
        cw_printf(w, CW_FUNCS, "    for (%s = 0; %s < %u; %s++)\n",
                  iv, iv, (unsigned)n, iv);
        if (ik != IK_COUNT) {
            const char *ex = int_bin_expr(e, op, ik, ck, l, r, pos);

            if (!ex)
                return false;
            cw_printf(w, CW_FUNCS, "        (%s).lane[%s] = (%s)(%s);\n",
                      d, iv, lane_ct ? lane_ct : "int32_t", ex);
        } else {
            if (!lane_ct)
                return false;
            cw_printf(w, CW_FUNCS, "        (%s).lane[%s] = (%s)((%s) %s (%s));\n",
                      d, iv, lane_ct, l, opstr, r);
        }
        cw_printf(w, CW_FUNCS, "}\n");
        return true;
    }
    return false;
}

static bool emit_loop_mask(Emit *e, const SirPlace *dst, const SirRvalue *rv,
                           uint32_t n, bool unary) {
    Cw *w = e->cw;
    const char *d = emitx_place(e, dst);
    uint32_t ni = (uint32_t)lv_rvalue_nops(rv);
    const SirOperand *a = ni > 0 ? lv_rvalue_op(rv, 0) : NULL;
    const SirOperand *b = ni > 1 ? lv_rvalue_op(rv, 1) : NULL;
    char iv[32];
    const char *l, *r;

    snprintf(iv, sizeof iv, "sc_i%u", (unsigned)e->ntemp++);
    cw_include(w, "stddef.h", true);
    cw_include(w, "stdint.h", true);
    l = lane_text(e, a, iv, false, true);
    r = unary ? NULL : lane_text(e, b, iv, false, true);
    cw_printf(w, CW_FUNCS, "{\n    size_t %s;\n", iv);
    cw_printf(w, CW_FUNCS, "    for (%s = 0; %s < %u; %s++)\n",
              iv, iv, (unsigned)n, iv);
    if (unary) {
        if (rv->sub == UN_BITNOT)
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(~(%s));\n", d, iv, l);
        else
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((%s) == 0) ? 0xFF : 0);\n",
                      d, iv, l);
    } else {
        switch (rv->sub) {
        case BIN_BITAND:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)((%s) & (%s));\n",
                      d, iv, l, r);
            break;
        case BIN_BITOR:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)((%s) | (%s));\n",
                      d, iv, l, r);
            break;
        case BIN_BITXOR:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)((%s) ^ (%s));\n",
                      d, iv, l, r);
            break;
        case BIN_LAND:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((%s) != 0 && (%s) != 0) ? 0xFF : 0);\n",
                      d, iv, l, r);
            break;
        case BIN_LOR:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((%s) != 0 || (%s) != 0) ? 0xFF : 0);\n",
                      d, iv, l, r);
            break;
        case BIN_EQ:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((%s) == (%s)) ? 0xFF : 0);\n",
                      d, iv, l, r);
            break;
        case BIN_NE:
            cw_printf(w, CW_FUNCS,
                      "        (%s).lane[%s] = (uint8_t)(((%s) != (%s)) ? 0xFF : 0);\n",
                      d, iv, l, r);
            break;
        default:
            return false;
        }
    }
    cw_printf(w, CW_FUNCS, "}\n");
    return true;
}

bool emit_vec_op(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rty;
    uint32_t n;
    bool vec_mode;
    bool unary;
    const SirOperand *a, *b;

    if (!e || !e->cw || !dst || !rv)
        return false;
    rty = mono_t(e, lv_rvalue_ty(rv));
    if (!rty || (rty->kind != TY_VEC && rty->kind != TY_MASK))
        return false;
    n = lanes_of(rty);
    if (!n)
        return false;
    vec_mode = e->cfg && e->cfg->simd == SIMD_VECTOR_SIZE;
    if (lv_rvalue_kind(rv) == RV_USE) {
        const char *d = emitx_place(e, dst);
        const char *s = lv_rvalue_nops(rv) > 0
                            ? emitx_operand(e, lv_rvalue_op(rv, 0)) : "0";

        cw_printf(e->cw, CW_FUNCS, "%s = %s;\n", d ? d : "0", s ? s : "0");
        return true;
    }
    unary = lv_rvalue_kind(rv) == RV_UNARY;
    a = lv_rvalue_nops(rv) > 0 ? lv_rvalue_op(rv, 0) : NULL;
    b = lv_rvalue_nops(rv) > 1 ? lv_rvalue_op(rv, 1) : NULL;
    if (rty->kind == TY_MASK && lv_rvalue_kind(rv) == RV_BINARY &&
        is_cmp_op(rv->sub) && a) {
        const Type *vty = mono_t(e, lv_operand_ty(a));

        if (vty && vty->kind == TY_VEC)
            return emit_loop_vec(e, dst, rv, vty, n, vec_mode, true, rty);
    }
    if (rty->kind == TY_MASK)
        return emit_loop_mask(e, dst, rv, n, unary);
    /* rty is TY_VEC */
    if (unary) {
        if (vec_mode) {
            const Type *lane = rty->elem;
            const char *d = emitx_place(e, dst);
            const char *l = a ? emitx_operand(e, a) : "0";
            const char *opstr = rv->sub == UN_NEG ? "-" :
                                rv->sub == UN_BITNOT ? "~" : NULL;

            if (opstr && lane && lane->kind == TY_PRIM &&
                (rv->sub == UN_BITNOT || lane->prim == P_F32 ||
                 lane->prim == P_F64)) {
                cw_printf(e->cw, CW_FUNCS, "%s = (%s(%s));\n",
                          d ? d : "0", opstr, l ? l : "0");
                return true;
            }
        }
        return emit_loop_vec(e, dst, rv, rty, n, vec_mode, false, rty);
    }
    if (!a || !b)
        return false;
    if (vec_mode) {
        const Type *at = mono_t(e, lv_operand_ty(a));
        const Type *bt = mono_t(e, lv_operand_ty(b));
        const Type *lane = rty->elem;
        bool is_float = lane && lane->kind == TY_PRIM &&
                        (lane->prim == P_F32 || lane->prim == P_F64);
        bool native_arith = is_float &&
                            (rv->sub == BIN_ADD || rv->sub == BIN_SUB ||
                             rv->sub == BIN_MUL || rv->sub == BIN_DIV);
        bool native_bits = rv->sub == BIN_BITAND ||
                           rv->sub == BIN_BITXOR || rv->sub == BIN_BITOR;
        const char *opstr = bin_op_str(rv->sub);

        if (native_bits || native_arith) {
            if (!(at && bt && at->kind == TY_VEC && bt->kind == TY_VEC && opstr))
                return false;
            const char *d = emitx_place(e, dst);
            const char *l = emitx_operand(e, a);
            const char *r = emitx_operand(e, b);

            cw_printf(e->cw, CW_FUNCS, "%s = ((%s) %s (%s));\n",
                      d ? d : "0", l ? l : "0", opstr, r ? r : "0");
            return true;
        }
    }
    return emit_loop_vec(e, dst, rv, rty, n, vec_mode, false, rty);
}
