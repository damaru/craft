#include "craft_math.h"
#include "exact_priv.h"

float sc_math_ldexpf(float x, int exp) {
    uint32_t u = sc_f32_to_bits(x);
    uint32_t sign = u & SC_F32_SIGN_MASK;
    int e = (int)((u >> 23) & 0xFFu);
    uint32_t sig;

    if (e == 0xFF || (u & ~SC_F32_SIGN_MASK) == 0 || exp == 0)
        return x;
    if (e == 0) {
        sig = u & SC_F32_MANT_MASK;
        e = -126;
        while ((sig & (UINT32_C(1) << 23)) == 0) {
            sig <<= 1;
            e--;
        }
    } else {
        sig = (u & SC_F32_MANT_MASK) | (UINT32_C(1) << 23);
        e -= 127;
    }
    if (exp > 512) exp = 512;
    if (exp < -512) exp = -512;
    return sc_pack_f32(sign, e + exp, sig << 2, 0);
}
