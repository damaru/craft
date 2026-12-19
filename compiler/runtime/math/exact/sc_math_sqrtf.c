#include "safec_math.h"
#include "exact_priv.h"

/* Exact bit-by-bit IEEE 754 binary32 square root (round-to-nearest-even). */
float sc_math_sqrtf(float x) {
    uint32_t u = sc_f32_to_bits(x);
    int e = (int)((u >> 23) & 0xFFu);
    uint32_t m, q = 0, s = 0, r;

    if (sc_f32_isnan(u))
        return x;
    if ((u & ~SC_F32_SIGN_MASK) == 0)
        return x;
    if (u & SC_F32_SIGN_MASK)
        return sc_bits_to_f32(SC_F32_QNAN);
    if (e == 0xFF)
        return x;

    if (e == 0) {
        m = u & SC_F32_MANT_MASK;
        e = -126;
        while ((m & (UINT32_C(1) << 23)) == 0) { m <<= 1; e--; }
    } else {
        m = (u & SC_F32_MANT_MASK) | (UINT32_C(1) << 23);
        e -= 127;
    }

    if (e & 1) {
        m <<= 1;
        e--;
    }
    e >>= 1;

    m <<= 1;
    r = UINT32_C(1) << 24;
    while (r != 0) {
        uint32_t t = s + r;
        if (t <= m) {
            s = t + r;
            m -= t;
            q += r;
        }
        m <<= 1;
        r >>= 1;
    }
    return sc_pack_f32(0, e, q << 1, m != 0);
}
