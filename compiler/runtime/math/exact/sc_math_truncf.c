#include "safec_math.h"
#include "exact_priv.h"

float sc_math_truncf(float x) {
    uint32_t u = sc_f32_to_bits(x);
    int e = (int)((u >> 23) & 0xFFu) - 127;
    uint32_t mask;

    if (e >= 23)
        return x;
    if (e < 0)
        return sc_bits_to_f32(u & SC_F32_SIGN_MASK);
    mask = SC_F32_MANT_MASK >> e;
    return sc_bits_to_f32(u & ~mask);
}
