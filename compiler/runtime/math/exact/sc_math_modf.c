#include "safec_math.h"
#include "exact_priv.h"

double sc_math_modf(double x, double *iptr) {
    uint64_t u = sc_f64_to_bits(x);
    uint64_t sign = u & SC_F64_SIGN_MASK;
    int e = (int)((u >> 52) & 0x7FFu) - 1023;
    uint64_t mask;
    double ip;

    if (sc_f64_isnan(u)) {
        if (iptr) *iptr = x;
        return x;
    }
    if (e >= 52) {
        if (iptr) *iptr = x;
        return sc_bits_to_f64(sign);
    }
    if (e < 0) {
        if (iptr) *iptr = sc_bits_to_f64(sign);
        return x;
    }
    mask = SC_F64_MANT_MASK >> e;
    if ((u & mask) == 0) {
        if (iptr) *iptr = x;
        return sc_bits_to_f64(sign);
    }
    ip = sc_bits_to_f64(u & ~mask);
    if (iptr) *iptr = ip;
    return x - ip;
}
