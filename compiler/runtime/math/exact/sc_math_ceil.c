#include "craft_math.h"
#include "exact_priv.h"

double sc_math_ceil(double x) {
    uint64_t u = sc_f64_to_bits(x);
    uint64_t sign = u & SC_F64_SIGN_MASK;
    int e = (int)((u >> 52) & 0x7FFu) - 1023;
    uint64_t mask;

    if (e >= 52)
        return x;
    if (e < 0) {
        if ((u & ~SC_F64_SIGN_MASK) == 0)
            return x;
        return sign ? sc_bits_to_f64(SC_F64_SIGN_MASK) : 1.0;
    }
    mask = SC_F64_MANT_MASK >> e;
    if ((u & mask) == 0)
        return x;
    if (!sign)
        u += (UINT64_C(1) << (52 - e));
    return sc_bits_to_f64(u & ~mask);
}
