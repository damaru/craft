#include "craft_math.h"
#include "exact_priv.h"

double sc_math_round_even(double x) {
    uint64_t u = sc_f64_to_bits(x);
    uint64_t sign = u & SC_F64_SIGN_MASK;
    int e = (int)((u >> 52) & 0x7FFu) - 1023;
    uint64_t mask, half, rem, unit;

    if (e >= 52)
        return x;
    if (e < -1)
        return sc_bits_to_f64(sign);
    if (e == -1) {
        /* 0.5 -> 0.0 (even); > 0.5 -> 1.0 */
        if ((u & SC_F64_MANT_MASK) == 0)
            return sc_bits_to_f64(sign);
        return sc_bits_to_f64(sign | UINT64_C(0x3FF0000000000000));
    }
    mask = SC_F64_MANT_MASK >> e;
    half = UINT64_C(1) << (51 - e);
    unit = UINT64_C(1) << (52 - e);
    rem = u & mask;
    if (rem > half || (rem == half && (u & unit)))
        u += unit;
    return sc_bits_to_f64(u & ~mask);
}
