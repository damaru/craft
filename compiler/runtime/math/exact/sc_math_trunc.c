#include "craft_math.h"
#include "exact_priv.h"

double sc_math_trunc(double x) {
    uint64_t u = sc_f64_to_bits(x);
    int e = (int)((u >> 52) & 0x7FFu) - 1023;
    uint64_t mask;

    if (e >= 52)
        return x;
    if (e < 0)
        return sc_bits_to_f64(u & SC_F64_SIGN_MASK);
    mask = SC_F64_MANT_MASK >> e;
    return sc_bits_to_f64(u & ~mask);
}
