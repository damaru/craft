#ifndef SC_MATH_EXACT_PRIV_H
#define SC_MATH_EXACT_PRIV_H

#include <stdint.h>
#include <string.h>

static inline uint64_t sc_f64_to_bits(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static inline double sc_bits_to_f64(uint64_t u) {
    double x;
    memcpy(&x, &u, sizeof x);
    return x;
}

static inline uint32_t sc_f32_to_bits(float x) {
    uint32_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static inline float sc_bits_to_f32(uint32_t u) {
    float x;
    memcpy(&x, &u, sizeof x);
    return x;
}

#define SC_F64_SIGN_MASK UINT64_C(0x8000000000000000)
#define SC_F64_EXP_MASK  UINT64_C(0x7FF0000000000000)
#define SC_F64_MANT_MASK UINT64_C(0x000FFFFFFFFFFFFF)
#define SC_F64_QNAN      UINT64_C(0x7FF8000000000000)
#define SC_F64_INF       UINT64_C(0x7FF0000000000000)

#define SC_F32_SIGN_MASK UINT32_C(0x80000000)
#define SC_F32_EXP_MASK  UINT32_C(0x7F800000)
#define SC_F32_MANT_MASK UINT32_C(0x007FFFFF)
#define SC_F32_QNAN      UINT32_C(0x7FC00000)
#define SC_F32_INF       UINT32_C(0x7F800000)

static inline int sc_f64_isnan(uint64_t u) {
    return (u & SC_F64_EXP_MASK) == SC_F64_EXP_MASK && (u & SC_F64_MANT_MASK) != 0;
}

static inline int sc_f32_isnan(uint32_t u) {
    return (u & SC_F32_EXP_MASK) == SC_F32_EXP_MASK && (u & SC_F32_MANT_MASK) != 0;
}

/* Portable 64x64 -> 128-bit unsigned multiplication (no __int128 required). */
static inline void sc_mul64_128(uint64_t a, uint64_t b, uint64_t *hi, uint64_t *lo) {
    uint64_t a0 = a & UINT64_C(0xFFFFFFFF), a1 = a >> 32;
    uint64_t b0 = b & UINT64_C(0xFFFFFFFF), b1 = b >> 32;
    uint64_t p00 = a0 * b0;
    uint64_t p01 = a0 * b1;
    uint64_t p10 = a1 * b0;
    uint64_t p11 = a1 * b1;
    uint64_t mid = (p00 >> 32) + (p01 & UINT64_C(0xFFFFFFFF)) + (p10 & UINT64_C(0xFFFFFFFF));
    *lo = (p00 & UINT64_C(0xFFFFFFFF)) | (mid << 32);
    *hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
}

/* Pack IEEE 754 f64 from sign, unbiased exponent e (for sig with bit 52 set,
 * or 0), and 55-bit significand `sig` with implicit bit at bit 54 (guard=bit 1,
 * round=bit 0, sticky in `sticky`). Round-to-nearest-even. */
static inline double sc_pack_f64(uint64_t sign, int e, uint64_t sig, int sticky) {
    int shift;
    uint64_t grs;

    if (sig == 0)
        return sc_bits_to_f64(sign);
    /* Normalize so bit 54 is the leading 1. */
    while (sig >= (UINT64_C(1) << 55)) {
        sticky |= (int)(sig & 1u);
        sig >>= 1;
        e++;
    }
    while (sig < (UINT64_C(1) << 54)) {
        sig <<= 1;
        e--;
    }
    /* Subnormal range: biased exp = e + 1023 <= 0 => shift right by 1 - (e + 1023). */
    if (e + 1023 <= 0) {
        shift = 1 - (e + 1023);
        if (shift >= 56) {
            sticky |= (sig != 0);
            sig = 0;
        } else {
            uint64_t mask = (UINT64_C(1) << shift) - 1u;
            if (sig & mask)
                sticky = 1;
            sig >>= shift;
        }
        e = -1023;
    }
    /* Round-to-nearest-even: guard = bit 1, round = bit 0, sticky = sticky. */
    grs = (sig & 3u);
    sig >>= 2;
    if ((grs & 2u) && ((grs & 1u) || sticky || (sig & 1u))) {
        sig++;
        if (e == -1023) {
            if (sig == (UINT64_C(1) << 52))
                e = -1022;
        } else if (sig == (UINT64_C(1) << 53)) {
            sig >>= 1;
            e++;
        }
    }
    if (e + 1023 >= 2047)
        return sc_bits_to_f64(sign | SC_F64_INF);
    if (e == -1023)
        return sc_bits_to_f64(sign | (sig & SC_F64_MANT_MASK));
    return sc_bits_to_f64(sign | ((uint64_t)(e + 1023) << 52) | (sig & SC_F64_MANT_MASK));
}

static inline float sc_pack_f32(uint32_t sign, int e, uint32_t sig, int sticky) {
    int shift;
    uint32_t grs;

    if (sig == 0)
        return sc_bits_to_f32(sign);
    while (sig >= (UINT32_C(1) << 26)) {
        sticky |= (int)(sig & 1u);
        sig >>= 1;
        e++;
    }
    while (sig < (UINT32_C(1) << 25)) {
        sig <<= 1;
        e--;
    }
    if (e + 127 <= 0) {
        shift = 1 - (e + 127);
        if (shift >= 27) {
            sticky |= (sig != 0);
            sig = 0;
        } else {
            uint32_t mask = (UINT32_C(1) << shift) - 1u;
            if (sig & mask)
                sticky = 1;
            sig >>= shift;
        }
        e = -127;
    }
    grs = (sig & 3u);
    sig >>= 2;
    if ((grs & 2u) && ((grs & 1u) || sticky || (sig & 1u))) {
        sig++;
        if (e == -127) {
            if (sig == (UINT32_C(1) << 23))
                e = -126;
        } else if (sig == (UINT32_C(1) << 24)) {
            sig >>= 1;
            e++;
        }
    }
    if (e + 127 >= 255)
        return sc_bits_to_f32(sign | SC_F32_INF);
    if (e == -127)
        return sc_bits_to_f32(sign | (sig & SC_F32_MANT_MASK));
    return sc_bits_to_f32(sign | ((uint32_t)(e + 127) << 23) | (sig & SC_F32_MANT_MASK));
}

#endif
