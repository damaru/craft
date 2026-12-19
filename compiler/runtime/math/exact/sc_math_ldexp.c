#include "safec_math.h"
#include "exact_priv.h"

double sc_math_ldexp(double x, int exp) {
    uint64_t u = sc_f64_to_bits(x);
    uint64_t sign = u & SC_F64_SIGN_MASK;
    int e = (int)((u >> 52) & 0x7FFu);
    uint64_t sig;

    if (e == 0x7FF || (u & ~SC_F64_SIGN_MASK) == 0 || exp == 0)
        return x;
    if (e == 0) {
        sig = u & SC_F64_MANT_MASK;
        e = -1022;
        while ((sig & (UINT64_C(1) << 52)) == 0) {
            sig <<= 1;
            e--;
        }
    } else {
        sig = (u & SC_F64_MANT_MASK) | (UINT64_C(1) << 52);
        e -= 1023;
    }
    if (exp > 4096) exp = 4096;
    if (exp < -4096) exp = -4096;
    return sc_pack_f64(sign, e + exp, sig << 2, 0);
}
