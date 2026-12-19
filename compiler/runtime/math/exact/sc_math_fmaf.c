#include "safec_math.h"
#include "exact_priv.h"

/* Exact IEEE 754 binary32 fused multiply-add via exact double product + single
 * rounding to binary32 (exact because 24+24 = 48 <= 53 bits of f64!). */
float sc_math_fmaf(float x, float y, float z) {
    uint32_t ux = sc_f32_to_bits(x), uy = sc_f32_to_bits(y), uz = sc_f32_to_bits(z);
    double dx, dy, dz, p, sum;
    uint64_t u;

    if (sc_f32_isnan(ux) || sc_f32_isnan(uy) || sc_f32_isnan(uz))
        return sc_bits_to_f32(SC_F32_QNAN);
    if (((ux >> 23) & 0xFFu) == 0xFF || ((uy >> 23) & 0xFFu) == 0xFF || ((uz >> 23) & 0xFFu) == 0xFF)
        return x * y + z;

    dx = (double)x;
    dy = (double)y;
    dz = (double)z;
    p = dx * dy; /* exact in binary64 */
    sum = p + dz;
    /* Handle double-rounding edge case when sum is an exact midpoint of binary32
     * with an odd LSB in binary64 by checking exact error term using TwoSum. */
    u = sc_f64_to_bits(sum);
    if ((u & UINT64_C(0x1FFFFFFF)) == UINT64_C(0x10000000)) {
        double a = (sc_f64_to_bits(p) & ~SC_F64_SIGN_MASK) >= (sc_f64_to_bits(dz) & ~SC_F64_SIGN_MASK) ? p : dz;
        double b = (a == p) ? dz : p;
        double err = b - (sum - a);
        if (err != 0.0) {
            int same_sign = ((sc_f64_to_bits(err) ^ u) & SC_F64_SIGN_MASK) == 0;
            u = same_sign ? (u + 1u) : (u - 1u);
            sum = sc_bits_to_f64(u);
        }
    }
    return (float)sum;
}
