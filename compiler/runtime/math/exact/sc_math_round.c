#include "craft_math.h"
#include "exact_priv.h"

double sc_math_round(double x) {
    uint64_t u = sc_f64_to_bits(x);
    uint64_t sign = u & SC_F64_SIGN_MASK;
    int e = (int)((u >> 52) & 0x7FFu) - 1023;
    uint64_t mask, half;

    if (e >= 52)
        return x;
    if (e < -1)
        return sc_bits_to_f64(sign);
    if (e == -1)
        return sc_bits_to_f64(sign | UINT64_C(0x3FF0000000000000));
    mask = SC_F64_MANT_MASK >> e;
    half = UINT64_C(1) << (51 - e);
    if (u & half)
        u += (UINT64_C(1) << (52 - e));
    return sc_bits_to_f64(u & ~mask);
}
