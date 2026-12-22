#include "craft_math.h"
#include "exact_priv.h"

/* Exact bit-by-bit IEEE 754 binary64 square root (round-to-nearest-even). */
double sc_math_sqrt(double x) {
    uint64_t u = sc_f64_to_bits(x);
    int e = (int)((u >> 52) & 0x7FFu);
    uint64_t m, q = 0, s = 0, r;

    if (sc_f64_isnan(u))
        return x;
    if ((u & ~SC_F64_SIGN_MASK) == 0)
        return x; /* +0.0 -> +0.0, -0.0 -> -0.0 */
    if (u & SC_F64_SIGN_MASK)
        return sc_bits_to_f64(SC_F64_QNAN);
    if (e == 0x7FF)
        return x; /* +Inf -> +Inf */

    if (e == 0) {
        m = u & SC_F64_MANT_MASK;
        e = -1022;
        while ((m & (UINT64_C(1) << 52)) == 0) { m <<= 1; e--; }
    } else {
        m = (u & SC_F64_MANT_MASK) | (UINT64_C(1) << 52);
        e -= 1023;
    }

    /* Ensure even exponent: m in [2^52, 2^54) => m * 2^e = (m * 2^(e&1)) * 2^(2k). */
    if (e & 1) {
        m <<= 1;
        e--;
    }
    e >>= 1;

    /* Shift m left by 1 so 1.0 is at bit 53; compute 54-bit root
     * (53 significand bits + 1 guard bit) with exact remainder. */
    m <<= 1;
    r = UINT64_C(1) << 53;
    while (r != 0) {
        uint64_t t = s + r;
        if (t <= m) {
            s = t + r;
            m -= t;
            q += r;
        }
        m <<= 1;
        r >>= 1;
    }
    /* q has bit 53 set (53-bit significand in bits 53..1, guard in bit 0).
     * Shift left by 1 so guard is bit 1 for sc_pack_f64; nonzero m => sticky. */
    return sc_pack_f64(0, e, q << 1, m != 0);
}
