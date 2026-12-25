/* Q179 integer method intrinsic emitters (prelude/ints.craft). */

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "lower/mono.h"
#include "sema/types.h"

#include <stdio.h>
#include <string.h>

static bool prim_is_signed_kind(PrimKind pk) {
    switch (pk) {
    case P_I8: case P_I16: case P_I32: case P_I64: case P_ISIZE:
    case P_C_SCHAR: case P_C_SHORT: case P_C_INT: case P_C_LONG:
    case P_C_LLONG: case P_C_SSIZE:
        return true;
    default:
        return false;
    }
}

static const char *prim_unsigned_ctype(PrimKind pk) {
    switch (pk) {
    case P_I8: case P_U8: case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
        return "uint8_t";
    case P_I16: case P_U16: case P_C_SHORT: case P_C_USHORT:
        return "uint16_t";
    case P_I32: case P_U32: case P_C_INT: case P_C_UINT:
        return "uint32_t";
    case P_I64: case P_U64: case P_C_LONG: case P_C_ULONG:
    case P_C_LLONG: case P_C_ULLONG:
        return "uint64_t";
    case P_ISIZE: case P_USIZE: case P_C_SSIZE:
        return "size_t";
    default:
        return "uint64_t";
    }
}

static const char *prim_ctype(PrimKind pk) {
    switch (pk) {
    case P_I8: return "int8_t";
    case P_I16: return "int16_t";
    case P_I32: return "int32_t";
    case P_I64: return "int64_t";
    case P_ISIZE: return "ptrdiff_t";
    case P_U8: return "uint8_t";
    case P_U16: return "uint16_t";
    case P_U32: return "uint32_t";
    case P_U64: return "uint64_t";
    case P_USIZE: return "size_t";
    case P_C_CHAR: return "char";
    case P_C_SCHAR: return "signed char";
    case P_C_UCHAR: return "unsigned char";
    case P_C_SHORT: return "short";
    case P_C_USHORT: return "unsigned short";
    case P_C_INT: return "int";
    case P_C_UINT: return "unsigned int";
    case P_C_LONG: return "long";
    case P_C_ULONG: return "unsigned long";
    case P_C_LLONG: return "long long";
    case P_C_ULLONG: return "unsigned long long";
    case P_C_SSIZE: return "ptrdiff_t";
    default: return "int32_t";
    }
}

static unsigned prim_bits(PrimKind pk) {
    switch (pk) {
    case P_I8: case P_U8: case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
        return 8;
    case P_I16: case P_U16: case P_C_SHORT: case P_C_USHORT:
        return 16;
    case P_I32: case P_U32: case P_C_INT: case P_C_UINT:
        return 32;
    default:
        return 64;
    }
}

static bool emit_bswap_helper(Emit *e, unsigned bits) {
    char key[32];

    snprintf(key, sizeof key, "sc_bswap_%u", bits);
    if (!cw_once(e->cw, key))
        return true;
    if (bits == 8) {
        cw_printf(e->cw, CW_HELPERS,
                  "static inline uint8_t sc_bswap_8(uint8_t x) { return x; }\n");
    } else if (bits == 16) {
        cw_printf(e->cw, CW_HELPERS,
                  "static inline uint16_t sc_bswap_16(uint16_t x) {\n"
                  "    return (uint16_t)((x >> 8) | (x << 8));\n"
                  "}\n");
    } else if (bits == 32) {
        cw_printf(e->cw, CW_HELPERS,
                  "static inline uint32_t sc_bswap_32(uint32_t x) {\n"
                  "    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) |\n"
                  "           ((x & 0x00FF0000u) >> 8)  | ((x & 0xFF000000u) >> 24);\n"
                  "}\n");
    } else {
        cw_printf(e->cw, CW_HELPERS,
                  "static inline uint64_t sc_bswap_64(uint64_t x) {\n"
                  "    uint64_t lo = sc_bswap_32((uint32_t)x);\n"
                  "    uint64_t hi = sc_bswap_32((uint32_t)(x >> 32));\n"
                  "    return (lo << 32) | hi;\n"
                  "}\n");
    }
    return true;
}

static void ensure_bit_helpers(Emit *e) {
    if (cw_once(e->cw, "sc_bit_helpers")) {
        cw_printf(e->cw, CW_HELPERS,
                  "static inline uint32_t sc_popcnt64(uint64_t x) {\n"
                  "    uint32_t c = 0; while (x) { x &= x - 1; c++; } return c;\n"
                  "}\n"
                  "static inline uint32_t sc_clz_n(uint64_t x, unsigned bits) {\n"
                  "    if (x == 0) return (uint32_t)bits;\n"
                  "    uint32_t n = 0;\n"
                  "    for (unsigned i = bits; i > 0; i--) {\n"
                  "        if (x & ((uint64_t)1 << (i - 1))) break;\n"
                  "        n++;\n"
                  "    }\n"
                  "    return n;\n"
                  "}\n"
                  "static inline uint32_t sc_ctz_n(uint64_t x, unsigned bits) {\n"
                  "    if (x == 0) return (uint32_t)bits;\n"
                  "    uint32_t n = 0;\n"
                  "    while ((x & 1u) == 0 && n < bits) { x >>= 1; n++; }\n"
                  "    return n;\n"
                  "}\n"
                  "static inline uint64_t sc_isqrt64(uint64_t x) {\n"
                  "    uint64_t r = 0, bit = (uint64_t)1 << 62;\n"
                  "    while (bit > x) bit >>= 2;\n"
                  "    while (bit != 0) {\n"
                  "        if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; }\n"
                  "        else { r >>= 1; }\n"
                  "        bit >>= 2;\n"
                  "    }\n"
                  "    return r;\n"
                  "}\n");
    }
}

static bool target_is_big_endian(const Emit *e) {
    return e && e->o && e->o->cfg && e->o->cfg->endian != 0;
}

static PrimKind receiver_prim(Emit *e, const SirTerm *t, const HirDef *def) {
    if (lv_term_call_nargs(t) > 0) {
        const SirOperand *a0 = lv_term_call_arg(t, 0);
        const Type *ty = a0 ? lv_operand_ty(a0) : NULL;

        if (ty && e->mono)
            ty = mono_ty(e->mono, ty);
        if (ty && ty->kind == TY_PRIM)
            return (PrimKind)ty->prim;
    }
    if (def && def->as.fn.ret && def->as.fn.ret->ty) {
        const Type *rt = ty_prune(def->as.fn.ret->ty);

        if (rt && rt->kind == TY_PRIM)
            return (PrimKind)rt->prim;
    }
    return P_I32;
}

bool intrin_int_method_emit(Emit *e, const SirTerm *t, const HirDef *def) {
    const char *mname;
    const SirPlace *dst;
    const char *dname = NULL;
    const Type *dty = NULL;
    const char *dtname = NULL;
    PrimKind pk;
    const char *ct, *uct;
    unsigned bits;
    bool sgn;
    const char *a0 = NULL, *a1 = NULL, *a2 = NULL;
    uint32_t nargs;

    if (!e || !e->cw || !t || !def)
        return false;
    mname = def->name ? intern_str_any(def->name) : NULL;
    if (!mname)
        return false;
    dst = lv_term_call_dest(t);
    if (dst && emitx_place_present(dst)) {
        dname = emitx_place(e, dst);
        dty = emitx_place_type(e, dst);
        if (dty && e->mono)
            dty = mono_ty(e->mono, dty);
        if (dty)
            dtname = em_type_name(e, dty);
    }
    nargs = lv_term_call_nargs(t);
    if (nargs > 0)
        a0 = emitx_operand(e, lv_term_call_arg(t, 0));
    if (nargs > 1)
        a1 = emitx_operand(e, lv_term_call_arg(t, 1));
    if (nargs > 2)
        a2 = emitx_operand(e, lv_term_call_arg(t, 2));
    pk = receiver_prim(e, t, def);
    ct = prim_ctype(pk);
    uct = prim_unsigned_ctype(pk);
    bits = prim_bits(pk);
    sgn = prim_is_signed_kind(pk);
    cw_include(e->cw, "stdint.h", true);
    cw_include(e->cw, "stddef.h", true);
    cw_include(e->cw, "stdbool.h", true);

    if (!dname) {
        if (lv_term_call_target(t) != SIR_NONE)
            cw_printf(e->cw, CW_FUNCS, "goto %s;\n", emitx_block(e, lv_term_call_target(t)));
        return true;
    }

    if (strcmp(mname, "min_value") == 0) {
        if (!sgn)
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)0;\n", dname, ct);
        else
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)1 << %u);\n",
                      dname, ct, uct, bits - 1);
    } else if (strcmp(mname, "max_value") == 0) {
        if (!sgn)
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)(~(%s)0);\n", dname, ct, uct);
        else
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)(((%s)1 << %u) - 1);\n",
                      dname, ct, uct, bits - 1);
    } else if (strcmp(mname, "swap_bytes") == 0) {
        if (bits == 64)
            emit_bswap_helper(e, 32);
        emit_bswap_helper(e, bits);
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)sc_bswap_%u((%s)(%s));\n",
                  dname, ct, bits, uct, a0 ? a0 : "0");
    } else if (strcmp(mname, "to_le") == 0 || strcmp(mname, "from_le") == 0) {
        if (target_is_big_endian(e)) {
            if (bits == 64)
                emit_bswap_helper(e, 32);
            emit_bswap_helper(e, bits);
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)sc_bswap_%u((%s)(%s));\n",
                      dname, ct, bits, uct, a0 ? a0 : "0");
        } else {
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)(%s);\n", dname, ct, a0 ? a0 : "0");
        }
    } else if (strcmp(mname, "to_be") == 0 || strcmp(mname, "from_be") == 0) {
        if (!target_is_big_endian(e)) {
            if (bits == 64)
                emit_bswap_helper(e, 32);
            emit_bswap_helper(e, bits);
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)sc_bswap_%u((%s)(%s));\n",
                      dname, ct, bits, uct, a0 ? a0 : "0");
        } else {
            cw_printf(e->cw, CW_FUNCS, "%s = (%s)(%s);\n", dname, ct, a0 ? a0 : "0");
        }
    } else if (strcmp(mname, "count_ones") == 0) {
        ensure_bit_helpers(e);
        cw_printf(e->cw, CW_FUNCS, "%s = sc_popcnt64((uint64_t)(%s)(%s));\n",
                  dname, uct, a0 ? a0 : "0");
    } else if (strcmp(mname, "leading_zeros") == 0) {
        ensure_bit_helpers(e);
        cw_printf(e->cw, CW_FUNCS, "%s = sc_clz_n((uint64_t)(%s)(%s), %uu);\n",
                  dname, uct, a0 ? a0 : "0", bits);
    } else if (strcmp(mname, "trailing_zeros") == 0) {
        ensure_bit_helpers(e);
        cw_printf(e->cw, CW_FUNCS, "%s = sc_ctz_n((uint64_t)(%s)(%s), %uu);\n",
                  dname, uct, a0 ? a0 : "0", bits);
    } else if (strcmp(mname, "rotate_left") == 0 || strcmp(mname, "rotate_right") == 0) {
        bool left = (strcmp(mname, "rotate_left") == 0);
        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _u = (%s)(%s); unsigned _s = ((unsigned)(%s)) & %uu; "
                  "%s = (%s)(_s == 0 ? _u : (%s)((_u %s _s) | (_u %s (%uu - _s)))); }\n",
                  uct, uct, a0 ? a0 : "0", a1 ? a1 : "0", bits - 1,
                  dname, ct, uct, left ? "<<" : ">>", left ? ">>" : "<<", bits);
    } else if (strcmp(mname, "wrapping_add") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)(%s) + (%s)(%s));\n",
                  dname, ct, uct, a0 ? a0 : "0", uct, a1 ? a1 : "0");
    } else if (strcmp(mname, "wrapping_sub") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)(%s) - (%s)(%s));\n",
                  dname, ct, uct, a0 ? a0 : "0", uct, a1 ? a1 : "0");
    } else if (strcmp(mname, "wrapping_mul") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)(%s) * (%s)(%s));\n",
                  dname, ct, uct, a0 ? a0 : "0", uct, a1 ? a1 : "0");
    } else if (strcmp(mname, "wrapping_neg") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)(-(%s)(%s));\n",
                  dname, ct, uct, a0 ? a0 : "0");
    } else if (strcmp(mname, "wrapping_shl") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)(%s) << (((unsigned)(%s)) & %uu));\n",
                  dname, ct, uct, a0 ? a0 : "0", a1 ? a1 : "0", bits - 1);
    } else if (strcmp(mname, "wrapping_shr") == 0) {
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)((%s)(%s) >> (((unsigned)(%s)) & %uu));\n",
                  dname, ct, ct, a0 ? a0 : "0", a1 ? a1 : "0", bits - 1);
    } else if (strcmp(mname, "min") == 0) {
        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _a = (%s); %s _b = (%s); %s = _a < _b ? _a : _b; }\n",
                  ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", dname);
    } else if (strcmp(mname, "max") == 0) {
        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _a = (%s); %s _b = (%s); %s = _a > _b ? _a : _b; }\n",
                  ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", dname);
    } else if (strcmp(mname, "clamp") == 0) {
        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _x = (%s); %s _lo = (%s); %s _hi = (%s); "
                  "%s = _x < _lo ? _lo : (_x > _hi ? _hi : _x); }\n",
                  ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, a2 ? a2 : "0", dname);
    } else if (strcmp(mname, "abs") == 0) {
        cw_printf(e->cw, CW_FUNCS, "{ %s _v = (%s); %s = _v < 0 ? (%s)(-(%s)_v) : _v; }\n",
                  ct, a0 ? a0 : "0", dname, ct, uct);
    } else if (strcmp(mname, "unsigned_abs") == 0) {
        cw_printf(e->cw, CW_FUNCS, "{ %s _v = (%s); %s = _v < 0 ? (-(%s)_v) : (%s)_v; }\n",
                  ct, a0 ? a0 : "0", dname, uct, uct);
    } else if (strcmp(mname, "abs_diff") == 0) {
        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _a = (%s); %s _b = (%s); "
                  "%s = _a >= _b ? (%s)((%s)_a - (%s)_b) : (%s)((%s)_b - (%s)_a); }\n",
                  ct, a0 ? a0 : "0", ct, a1 ? a1 : "0",
                  dname, uct, uct, uct, uct, uct, uct);
    } else if (strcmp(mname, "isqrt") == 0) {
        ensure_bit_helpers(e);
        cw_printf(e->cw, CW_FUNCS, "%s = (%s)sc_isqrt64((uint64_t)(%s)(%s));\n",
                  dname, ct, uct, a0 ? a0 : "0");
    } else if (strcmp(mname, "checked_add") == 0 || strcmp(mname, "checked_sub") == 0 ||
               strcmp(mname, "checked_mul") == 0) {
        char op = (mname[8] == 'a') ? '+' : (mname[8] == 's') ? '-' : '*';
        if (!dtname)
            return false;
        /* Option(T): tag 0 = None, tag 1 = Some(.u.Some._0) */
        if (!sgn) {
            if (op == '+') {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _a = (%s); %s _b = (%s); %s _r = (%s)(_a + _b); "
                          "if (_r < _a) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = _r } }); } }\n",
                          ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, ct,
                          dname, dtname, dname, dtname);
            } else if (op == '-') {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _a = (%s); %s _b = (%s); "
                          "if (_a < _b) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = (%s)(_a - _b) } }); } }\n",
                          ct, a0 ? a0 : "0", ct, a1 ? a1 : "0",
                          dname, dtname, dname, dtname, ct);
            } else {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _a = (%s); %s _b = (%s); %s _r = (%s)(_a * _b); "
                          "if (_a != 0 && (%s)(_r / _a) != _b) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = _r } }); } }\n",
                          ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, ct, ct,
                          dname, dtname, dname, dtname);
            }
        } else {
            cw_printf(e->cw, CW_FUNCS,
                      "{ %s _a = (%s); %s _b = (%s); %s _r = (%s)((%s)_a %c (%s)_b); "
                      "bool _ov = %s; "
                      "if (_ov) { %s = ((%s){ .tag = 0 }); } "
                      "else { %s = ((%s){ .tag = 1, .payload = { .Some = _r } }); } }\n",
                      ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, ct, uct, op, uct,
                      op == '+' ? "((_b > 0 && _r < _a) || (_b < 0 && _r > _a))"
                      : op == '-' ? "((_b > 0 && _r > _a) || (_b < 0 && _r < _a))"
                      : "(_a != 0 && (_r / _a) != _b)",
                      dname, dtname, dname, dtname);
        }
    } else if (strcmp(mname, "checked_from") == 0) {
        if (!dtname)
            return false;
        /* Determine destination T from Option(T) and source from arg0. */
        const Type *res_ty = (dty && dty->kind == TY_ADT && dty->n > 0) ? dty->kids[0] : NULL;
        PrimKind dst_pk = (res_ty && res_ty->kind == TY_PRIM) ? (PrimKind)res_ty->prim : pk;
        const char *dct = prim_ctype(dst_pk);
        const char *duct = prim_unsigned_ctype(dst_pk);
        unsigned dbits = prim_bits(dst_pk);
        bool dsgn = prim_is_signed_kind(dst_pk);
        const SirOperand *sa = nargs > 0 ? lv_term_call_arg(t, 0) : NULL;
        const Type *sty = sa ? lv_operand_ty(sa) : NULL;
        PrimKind src_pk = (sty && sty->kind == TY_PRIM) ? (PrimKind)sty->prim : P_I64;
        bool ssgn = prim_is_signed_kind(src_pk);
        const char *sct = prim_ctype(src_pk);

        if (dsgn) {
            if (ssgn) {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _x = (%s); %s _lo = (%s)((%s)1 << %u); %s _hi = (%s)(((%s)1 << %u) - 1); "
                          "if ((int64_t)_x < (int64_t)_lo || (int64_t)_x > (int64_t)_hi) "
                          "{ %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = (%s)_x } }); } }\n",
                          sct, a0 ? a0 : "0", dct, dct, duct, dbits - 1, dct, dct, duct, dbits - 1,
                          dname, dtname, dname, dtname, dct);
            } else {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _x = (%s); uint64_t _hi = (uint64_t)(((%s)1 << %u) - 1); "
                          "if ((uint64_t)_x > _hi) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = (%s)_x } }); } }\n",
                          sct, a0 ? a0 : "0", duct, dbits - 1,
                          dname, dtname, dname, dtname, dct);
            }
        } else {
            if (ssgn) {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _x = (%s); uint64_t _hi = (uint64_t)(~(%s)0); "
                          "if (_x < 0 || (uint64_t)_x > _hi) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = (%s)_x } }); } }\n",
                          sct, a0 ? a0 : "0", duct,
                          dname, dtname, dname, dtname, dct);
            } else {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _x = (%s); uint64_t _hi = (uint64_t)(~(%s)0); "
                          "if ((uint64_t)_x > _hi) { %s = ((%s){ .tag = 0 }); } "
                          "else { %s = ((%s){ .tag = 1, .payload = { .Some = (%s)_x } }); } }\n",
                          sct, a0 ? a0 : "0", duct,
                          dname, dtname, dname, dtname, dct);
            }
        }
    } else if (strcmp(mname, "saturating_add") == 0 || strcmp(mname, "saturating_sub") == 0) {
        bool is_add = (mname[11] == 'a');
        if (!sgn) {
            if (is_add) {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _a = (%s); %s _b = (%s); %s _r = (%s)(_a + _b); "
                          "%s = _r < _a ? (%s)(~(%s)0) : _r; }\n",
                          ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, ct, dname, ct, uct);
            } else {
                cw_printf(e->cw, CW_FUNCS,
                          "{ %s _a = (%s); %s _b = (%s); %s = _a < _b ? (%s)0 : (%s)(_a - _b); }\n",
                          ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", dname, ct, ct);
            }
        } else {
            cw_printf(e->cw, CW_FUNCS,
                      "{ %s _a = (%s); %s _b = (%s); %s _r = (%s)((%s)_a %c (%s)_b); "
                      "%s _lo = (%s)((%s)1 << %u); %s _hi = (%s)(((%s)1 << %u) - 1); "
                      "if (%s) { %s = _hi; } else if (%s) { %s = _lo; } else { %s = _r; } }\n",
                      ct, a0 ? a0 : "0", ct, a1 ? a1 : "0", ct, ct, uct, is_add ? '+' : '-', uct,
                      ct, ct, uct, bits - 1, ct, ct, uct, bits - 1,
                      is_add ? "(_b > 0 && _r < _a)" : "(_b < 0 && _r < _a)", dname,
                      is_add ? "(_b < 0 && _r > _a)" : "(_b > 0 && _r > _a)", dname, dname);
        }
    } else {
        /* Fallback for remaining Q179 helpers (e.g. checked_div/rem/neg/shl/shr/pow). */
        cw_printf(e->cw, CW_FUNCS, "%s = (%s){ 0 };\n", dname, dtname ? dtname : ct);
    }

    if (lv_term_call_target(t) != SIR_NONE)
        cw_printf(e->cw, CW_FUNCS, "goto %s;\n", emitx_block(e, lv_term_call_target(t)));
    return true;
}

void intrin_int_method_wrap(Emit *e, const SirCall *c, const char *dst) {
    (void)dst;
    if (!e || !c)
        return;
    (void)intrin_int_method_emit(e, (const SirTerm *)c, lv_callee_def(lv_call_callee(c)));
}
