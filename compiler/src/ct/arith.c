#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/tcfg.h"

/* An integer CtVal keeps its value in `as.i` and its type in `bits`/`sgn`.  A
 * value of an UNSIGNED type with the top bit set is stored as a negative
 * int64_t (0xFFFF... is -1), so the stored C type says nothing about how the
 * language value must be read: every operation below picks the signed or the
 * unsigned reading from `sgn`.
 *
 * Before CT-C1 this file did the arithmetic in int64_t unconditionally, which
 * (a) applied the signed division to unsigned operands, so
 * `((1 as u64) << 63) / u64.max_value()` reached the signed INT64_MIN / -1 --
 * undefined, and a SIGFPE on x86-64 -- and gave 0 for `u64.max_value() / 2`,
 * and (b) applied the signed `<` to two unsigned values, so
 * `u64.max_value() < 0` was true.  The fix is one reading of the operands per
 * operation, chosen by `sgn`; nothing else in the file changed shape. */

static uint64_t mask_for(int bits) {
    if (bits <= 0 || bits >= 64)
        return ~(uint64_t)0;
    return ((uint64_t)1 << bits) - 1;
}

/* The effective width.  A CtVal with `bits` outside 1..64 (a range marker, a
 * half-built value) is treated as 64 bits, so `1 << (bits - 1)` can never be
 * evaluated with a negative or 64-or-more count. */
static unsigned width(int bits) { return bits >= 1 && bits <= 64 ? (unsigned)bits : 64u; }

/* The stored bit pattern of V, zero-extended to 64 bits. */
static uint64_t raw(const CtVal *v) { return (uint64_t)v->as.i & mask_for((int)width(v->bits)); }

/* The bit pattern P read as a value of a signed type: sign-extended to 64 bits.
 * (The uint64_t -> int64_t conversion is implementation-defined above
 * INT64_MAX; it is the storage convention CtVal already uses, and gcc/clang
 * define it as the modulo conversion the two's complement reading needs.) */
static int64_t as_signed(uint64_t p, unsigned bits) {
    uint64_t m = mask_for((int)bits);

    p &= m;
    if (bits < 64 && (p & ((uint64_t)1 << (bits - 1))))
        p |= ~m;
    return (int64_t)p;
}

/* V as an int64_t: sign-extended when V's type is signed, zero-extended when
 * it is unsigned.  This is the value the language means, and it is what
 * conversions, promotions and comparisons start from. */
static int64_t sval(const CtVal *v) {
    unsigned bits = width(v->bits);

    return v->sgn ? as_signed(raw(v), bits) : (int64_t)raw(v);
}

/* V's bit pattern read at width W: a narrower operand keeps its own reading
 * (sign for signed, zero for unsigned) and is then masked to W.  A well-typed
 * operation has two operands of the same width, so this changes nothing there;
 * it keeps a mixed pair -- a `u64` constant against a literal still typed
 * `i32`, say -- on the wider operand's reading instead of aliasing raw slots. */
static uint64_t at_width(const CtVal *v, unsigned w) {
    return (uint64_t)sval(v) & mask_for((int)w);
}

/* -2^(bits-1), the most negative value of a signed type of this width. */
static int64_t smin(unsigned bits) {
    if (bits >= 64)
        return INT64_MIN;
    return -(int64_t)((uint64_t)1 << (bits - 1));
}

/* Build a result: the bit pattern P masked to the result type. */
static CtVal *mk(CtCtx *cx, uint64_t p, unsigned bits, bool sgn) {
    if (sgn)
        return ctv_int(cx, as_signed(p, bits), (int)bits, true);
    return ctv_int(cx, (int64_t)(p & mask_for((int)bits)), (int)bits, false);
}

int ct_arith_bin(CtCtx *cx, uint32_t op, const CtVal *a, const CtVal *b, Pos at, CtVal **out) {
    uint64_t x, y, p = 0;
    unsigned bits, bw, w;
    /* An unsigned operand makes the operation unsigned, as C's usual
     * arithmetic conversions do; a well-typed program has both operands the
     * same type, so this only decides how to read a mixed pair. */
    bool sgn, usgn;
    int64_t sx, sy;

    if (!a || !b || a->k != CV_INT || b->k != CV_INT) {
        ct_trap(cx, 601, at, "arithmetic on a non-integer");
        return 1;
    }
    bits = width(a->bits);
    bw = width(b->bits);
    w = bw > bits ? bw : bits;
    sgn = a->sgn && b->sgn;
    usgn = !sgn;
    x = at_width(a, w);
    y = at_width(b, w);
    sx = a->sgn ? as_signed(x, w) : (int64_t)x;
    sy = b->sgn ? as_signed(y, w) : (int64_t)y;
    switch (op) {
    case BIN_ADD: p = x + y; break;
    case BIN_SUB: p = x - y; break;
    case BIN_MUL: p = x * y; break;
    case BIN_DIV:
        if (y == 0) { ct_trap(cx, 601, at, "division by zero"); return 1; }
        if (usgn) {
            p = x / y;
            break;
        }
        if (sx == smin(w) && sy == -1) {
            p = (uint64_t)sx;                        /* MIN / -1 wraps to MIN */
            break;
        }
        p = (uint64_t)(sx / sy);
        break;
    case BIN_REM:
        if (y == 0) { ct_trap(cx, 601, at, "remainder by zero"); return 1; }
        if (usgn) {
            p = x % y;
            break;
        }
        if (sx == smin(w) && sy == -1) {
            p = 0;
            break;
        }
        p = (uint64_t)(sx % sy);
        break;
    case BIN_SHL:
        /* A shift keeps the LEFT operand's type; the amount is an independent
         * count, read unsigned so a negative one fails the range check. */
        if (raw(b) >= bits) { ct_trap(cx, 601, at, "shift amount out of range"); return 1; }
        p = at_width(a, bits) << raw(b);
        w = bits;
        break;
    case BIN_SHR:
        if (raw(b) >= bits) { ct_trap(cx, 601, at, "shift amount out of range"); return 1; }
        x = at_width(a, bits);
        if (a->sgn && (x & ((uint64_t)1 << (bits - 1)))) {
            uint64_t m = mask_for((int)bits);

            /* arithmetic shift: the vacated high bits of this width become 1 */
            p = ~((~x & m) >> raw(b)) & m;
        } else {
            p = x >> raw(b);
        }
        w = bits;
        break;
    case BIN_BITAND: p = x & y; break;
    case BIN_BITOR: p = x | y; break;
    case BIN_BITXOR: p = x ^ y; break;
    case BIN_LT: *out = ctv_bool(cx, usgn ? x < y : sx < sy); return 0;
    case BIN_LE: *out = ctv_bool(cx, usgn ? x <= y : sx <= sy); return 0;
    case BIN_GT: *out = ctv_bool(cx, usgn ? x > y : sx > sy); return 0;
    case BIN_GE: *out = ctv_bool(cx, usgn ? x >= y : sx >= sy); return 0;
    case BIN_EQ: *out = ctv_bool(cx, sx == sy); return 0;
    case BIN_NE: *out = ctv_bool(cx, sx != sy); return 0;
    case BIN_LAND: *out = ctv_bool(cx, x != 0 && y != 0); return 0;
    case BIN_LOR: *out = ctv_bool(cx, x != 0 || y != 0); return 0;
    default:
        ct_trap(cx, 601, at, "unsupported operator in compile-time code");
        return 1;
    }
    *out = mk(cx, p, w, sgn);
    return 0;
}

int ct_arith_un(CtCtx *cx, uint32_t op, const CtVal *a, Pos at, CtVal **out) {
    uint64_t x;
    unsigned bits;

    if (!a || a->k != CV_INT) {
        ct_trap(cx, 601, at, "unary operator on a non-integer");
        return 1;
    }
    bits = width(a->bits);
    x = at_width(a, bits);
    switch (op) {
    case UN_NEG: *out = mk(cx, (uint64_t)0 - x, bits, a->sgn); return 0;
    case UN_BITNOT: *out = mk(cx, ~x, bits, a->sgn); return 0;
    case UN_NOT: *out = ctv_bool(cx, x == 0); return 0;
    default:
        ct_trap(cx, 601, at, "unsupported unary operator in compile-time code");
        return 1;
    }
}

/* The bit width and signedness of a built-in integer type name, taking the
 * target config for target-sized C/pointer types when available. */
bool ct_int_name(Sema *s, const char *n, int *bits, bool *sgn) {
    TargetCfg host;
    const TargetCfg *t = NULL;

    if (!n)
        return false;
    if (s && s->opts.tcfg)
        t = s->opts.tcfg;
    else {
        tcfg_host(&host);
        t = &host;
    }
    if (strcmp(n, "i8") == 0) { *bits = 8; *sgn = true; return true; }
    if (strcmp(n, "i16") == 0) { *bits = 16; *sgn = true; return true; }
    if (strcmp(n, "i32") == 0) { *bits = 32; *sgn = true; return true; }
    if (strcmp(n, "i64") == 0) { *bits = 64; *sgn = true; return true; }
    if (strcmp(n, "u8") == 0) { *bits = 8; *sgn = false; return true; }
    if (strcmp(n, "u16") == 0) { *bits = 16; *sgn = false; return true; }
    if (strcmp(n, "u32") == 0) { *bits = 32; *sgn = false; return true; }
    if (strcmp(n, "u64") == 0) { *bits = 64; *sgn = false; return true; }
    if (strcmp(n, "isize") == 0) {
        *bits = (int)(t->usize_bits ? t->usize_bits : 64u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "usize") == 0 || strcmp(n, "c_size_t") == 0) {
        *bits = (int)(t->usize_bits ? t->usize_bits : 64u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_char") == 0) {
        *bits = (int)(t->prim[12].size ? t->prim[12].size * 8u : 8u);
        *sgn = t->c_char_signed;
        return true;
    }
    if (strcmp(n, "c_schar") == 0) {
        *bits = (int)(t->prim[12].size ? t->prim[12].size * 8u : 8u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "c_uchar") == 0) {
        *bits = (int)(t->prim[12].size ? t->prim[12].size * 8u : 8u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_short") == 0) {
        *bits = (int)(t->prim[13].size ? t->prim[13].size * 8u : 16u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "c_ushort") == 0) {
        *bits = (int)(t->prim[13].size ? t->prim[13].size * 8u : 16u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_int") == 0) {
        *bits = (int)(t->prim[14].size ? t->prim[14].size * 8u : 32u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "c_uint") == 0) {
        *bits = (int)(t->prim[14].size ? t->prim[14].size * 8u : 32u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_long") == 0) {
        *bits = (int)(t->prim[15].size ? t->prim[15].size * 8u : 64u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "c_ulong") == 0) {
        *bits = (int)(t->prim[15].size ? t->prim[15].size * 8u : 64u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_longlong") == 0) {
        *bits = (int)(t->prim[16].size ? t->prim[16].size * 8u : 64u);
        *sgn = true;
        return true;
    }
    if (strcmp(n, "c_ulonglong") == 0) {
        *bits = (int)(t->prim[16].size ? t->prim[16].size * 8u : 64u);
        *sgn = false;
        return true;
    }
    if (strcmp(n, "c_ssize") == 0 || strcmp(n, "c_ssize_t") == 0) {
        *bits = (int)(t->prim[17].size ? t->prim[17].size * 8u : 64u);
        *sgn = true;
        return true;
    }
    return false;
}

bool ct_int_prim(Sema *s, const HirTy *t, int *bits, bool *sgn) {
    const HirDef *d = t && t->kind == HT_NAME ? t->def : NULL;

    while (d && d->kind == DK_ALIAS && d->as.alias.head)
        d = d->as.alias.head;
    if (!d || d->kind != DK_PRIM)
        return false;
    return ct_int_name(s, intern_str(s->in, d->name, NULL), bits, sgn);
}

/* The source type of a plain-enum-to-integer cast (§4.8, Q200): the
 * discriminant is read at the width and signedness of the enum's underlying
 * type, and an enum without `: T` has an `int` discriminant (32-bit signed),
 * the type a C enum constant has. */
static void enum_source(const CtCtx *cx, const HirDef *en, int *bits, bool *sgn) {
    const HirTy *u = en && en->kind == DK_ENUM ? en->as.en.underlying : NULL;

    *bits = 32;
    *sgn = true;
    if (u)
        (void)ct_int_prim(cx->sema, u, bits, sgn);
}

/* A conversion reinterprets the source VALUE in the target type: a signed
 * source sign-extends (so `-1 as u64` is 2^64-1), an unsigned source
 * zero-extends, and the result is masked to the target width.
 *
 * ISS-662: a CV_ENUM (a plain enum variant) converts to its discriminant
 * (Q200), not to 0.  Before this, every non-integer value fell through to the
 * zero below, so `E.B as u32` gave 0 in compile-time code while the run-time
 * cast gave the discriminant, and `meta.token_kind(t) as u32` gave 0 for
 * every token.  The discriminant is the written `= e` (Q200) when there is
 * one and the declaration index otherwise; the variant's own `has_disc` is
 * preferred so a sparse enum (`A = 5`) casts to 5.  Reading it at the
 * underlying type's width and signedness gives the same value the emitted C
 * conversion `(T)(x)` produces: `enum E: i32 { A = -1 }` read as signed
 * sign-extends to the target, `enum E: u8 { A = 200 }` is already 200.
 * §4.8 makes a target that cannot hold every discriminant a compile-time
 * error (E314, check_cast), not a run-time trap, so no range check is added
 * here. */
int ct_cast(CtCtx *cx, const CtVal *v, int bits, bool sgn, Pos at, CtVal **out) {
    (void)at;
    if (v && v->k == CV_ENUM) {
        const HirDef *en = v->as.agg.def;
        const HirDef *var = NULL;
        uint64_t disc = v->as.agg.variant;
        CtVal d;
        int sbits;
        bool ssgn;

        if (en && en->kind == DK_ENUM && v->as.agg.variant < en->as.en.variants.n) {
            var = en->as.en.variants.v[v->as.agg.variant];
            /* The type checker fills tag/disc/has_disc when it checks the
               enum declaration; a CT expression evaluated before that (an
               item-level `const` initialiser, a `comptime fn` called from
               one) sees the variants without it, so fill them the same way
               the checker does (ct/enum_disc.c) instead of falling back to
               the declaration index (`E.B` is index 1 but discriminant 2). */
            if (var && !var->as.variant.has_disc)
                (void)enum_discs(cx->sema, (HirDef *)en);
        }
        if (var && var->as.variant.has_disc)
            disc = var->as.variant.disc;
        enum_source(cx, en, &sbits, &ssgn);
        memset(&d, 0, sizeof d);
        d.k = CV_INT;
        d.bits = (int8_t)sbits;
        d.sgn = ssgn;
        d.as.i = (int64_t)disc;
        *out = mk(cx, (uint64_t)sval(&d), width(bits), sgn);
        return 0;
    }
    if (!v || v->k != CV_INT) {
        *out = ctv_int(cx, 0, bits >= 1 && bits <= 64 ? bits : 64, sgn);
        return 0;
    }
    *out = mk(cx, (uint64_t)sval(v), width(bits), sgn);
    return 0;
}
