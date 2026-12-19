#include "safec_math.h"
#include "exact_priv.h"

double sc_math_frexp(double x, int *exp) {
    uint64_t u = sc_f64_to_bits(x);
    int e = (int)((u >> 52) & 0x7FFu);

    if (e == 0) {
        if ((u & ~SC_F64_SIGN_MASK) == 0) {
            if (exp) *exp = 0;
            return x;
        }
        /* Subnormal: multiply by 2^64 to normalize. */
        u = sc_f64_to_bits(x * sc_bits_to_f64(UINT64_C(0x43F0000000000000)));
        e = (int)((u >> 52) & 0x7FFu) - 64;
    } else if (e == 0x7FF) {
        if (exp) *exp = 0;
        return x;
    }
    if (exp) *exp = e - 1022;
    u = (u & ~SC_F64_EXP_MASK) | UINT64_C(0x3FE0000000000000);
    return sc_bits_to_f64(u);
}
