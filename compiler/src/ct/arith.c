#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"

static uint64_t mask_for(int bits) {
    if (bits <= 0 || bits >= 64)
        return ~(uint64_t)0;
    return ((uint64_t)1 << bits) - 1;
}

static int64_t wrap_u(uint64_t v, int bits) {
    uint64_t m = mask_for(bits);

    v &= m;
    if (bits < 64 && bits > 0 && (v & ((uint64_t)1 << (bits - 1))))
        v |= ~m;
    return (int64_t)v;
}

static int64_t norm(const CtVal *v) {
    if (v->k != CV_INT)
        return 0;
    return v->sgn ? wrap_u((uint64_t)v->as.i, v->bits) : (int64_t)((uint64_t)v->as.i & mask_for(v->bits));
}

int ct_arith_bin(CtCtx *cx, uint32_t op, const CtVal *a, const CtVal *b, Pos at, CtVal **out) {
    int64_t x, y, r = 0;
    unsigned bits;
    bool sgn;

    if (!a || !b || a->k != CV_INT || b->k != CV_INT) {
        ct_trap(cx, 601, at, "arithmetic on a non-integer");
        return 1;
    }
    x = norm(a);
    y = norm(b);
    bits = (unsigned)a->bits;
    sgn = a->sgn;
    switch (op) {
    case BIN_ADD: r = wrap_u((uint64_t)x + (uint64_t)y, (int)bits); break;
    case BIN_SUB: r = wrap_u((uint64_t)x - (uint64_t)y, (int)bits); break;
    case BIN_MUL: r = wrap_u((uint64_t)x * (uint64_t)y, (int)bits); break;
    case BIN_DIV:
        if (y == 0) { ct_trap(cx, 601, at, "division by zero"); return 1; }
        if (sgn && x == (int64_t)((uint64_t)1 << (bits - 1)) && y == -1) {
            r = x;                                   /* MIN / -1 wraps to MIN */
            break;
        }
        r = x / y;
        break;
    case BIN_REM:
        if (y == 0) { ct_trap(cx, 601, at, "remainder by zero"); return 1; }
        if (sgn && x == (int64_t)((uint64_t)1 << (bits - 1)) && y == -1) {
            r = 0;
            break;
        }
        r = x % y;
        break;
    case BIN_SHL:
        if ((uint64_t)y >= bits) { ct_trap(cx, 601, at, "shift amount out of range"); return 1; }
        r = wrap_u((uint64_t)x << y, (int)bits);
        break;
    case BIN_SHR:
        if ((uint64_t)y >= bits) { ct_trap(cx, 601, at, "shift amount out of range"); return 1; }
        r = sgn ? (x >> y) : (int64_t)((uint64_t)x >> y);
        r = wrap_u((uint64_t)r, (int)bits);
        break;
    case BIN_BITAND: r = wrap_u((uint64_t)x & (uint64_t)y, (int)bits); break;
    case BIN_BITOR: r = wrap_u((uint64_t)x | (uint64_t)y, (int)bits); break;
    case BIN_BITXOR: r = wrap_u((uint64_t)x ^ (uint64_t)y, (int)bits); break;
    case BIN_LT: *out = ctv_bool(cx, x < y); return 0;
    case BIN_LE: *out = ctv_bool(cx, x <= y); return 0;
    case BIN_GT: *out = ctv_bool(cx, x > y); return 0;
    case BIN_GE: *out = ctv_bool(cx, x >= y); return 0;
    case BIN_EQ: *out = ctv_bool(cx, x == y); return 0;
    case BIN_NE: *out = ctv_bool(cx, x != y); return 0;
    case BIN_LAND: *out = ctv_bool(cx, x != 0 && y != 0); return 0;
    case BIN_LOR: *out = ctv_bool(cx, x != 0 || y != 0); return 0;
    default:
        ct_trap(cx, 601, at, "unsupported operator in compile-time code");
        return 1;
    }
    *out = ctv_int(cx, r, (int)bits, sgn);
    return 0;
}

int ct_arith_un(CtCtx *cx, uint32_t op, const CtVal *a, Pos at, CtVal **out) {
    int64_t x;
    unsigned bits;
    bool sgn;

    if (!a || a->k != CV_INT) {
        ct_trap(cx, 601, at, "unary operator on a non-integer");
        return 1;
    }
    x = norm(a);
    bits = (unsigned)a->bits;
    sgn = a->sgn;
    switch (op) {
    case UN_NEG: *out = ctv_int(cx, wrap_u((uint64_t)0 - (uint64_t)x, (int)bits), (int)bits, sgn); return 0;
    case UN_BITNOT: *out = ctv_int(cx, wrap_u(~(uint64_t)x, (int)bits), (int)bits, sgn); return 0;
    case UN_NOT: *out = ctv_bool(cx, x == 0); return 0;
    default:
        ct_trap(cx, 601, at, "unsupported unary operator in compile-time code");
        return 1;
    }
}

int ct_cast(CtCtx *cx, const CtVal *v, int bits, bool sgn, Pos at, CtVal **out) {
    int64_t x;

    (void)cx;
    (void)at;
    if (!v || v->k != CV_INT) {
        *out = ctv_int(cx, 0, bits ? bits : 64, sgn);
        return 0;
    }
    x = norm(v);
    *out = ctv_int(cx, wrap_u((uint64_t)x, bits), bits, sgn);
    return 0;
}
