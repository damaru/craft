#include "safec_math.h"
#include "exact_priv.h"

float sc_math_roundf(float x) {
    uint32_t u = sc_f32_to_bits(x);
    uint32_t sign = u & SC_F32_SIGN_MASK;
    int e = (int)((u >> 23) & 0xFFu) - 127;
    uint32_t mask, half;

    if (e >= 23)
        return x;
    if (e < -1)
        return sc_bits_to_f32(sign);
    if (e == -1)
        return sc_bits_to_f32(sign | UINT32_C(0x3F800000));
    mask = SC_F32_MANT_MASK >> e;
    half = UINT32_C(1) << (22 - e);
    if (u & half)
        u += (UINT32_C(1) << (23 - e));
    return sc_bits_to_f32(u & ~mask);
}
