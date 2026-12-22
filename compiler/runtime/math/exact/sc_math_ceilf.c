#include "craft_math.h"
#include "exact_priv.h"

float sc_math_ceilf(float x) {
    uint32_t u = sc_f32_to_bits(x);
    uint32_t sign = u & SC_F32_SIGN_MASK;
    int e = (int)((u >> 23) & 0xFFu) - 127;
    uint32_t mask;

    if (e >= 23)
        return x;
    if (e < 0) {
        if ((u & ~SC_F32_SIGN_MASK) == 0)
            return x;
        return sign ? sc_bits_to_f32(SC_F32_SIGN_MASK) : 1.0f;
    }
    mask = SC_F32_MANT_MASK >> e;
    if ((u & mask) == 0)
        return x;
    if (!sign)
        u += (UINT32_C(1) << (23 - e));
    return sc_bits_to_f32(u & ~mask);
}
