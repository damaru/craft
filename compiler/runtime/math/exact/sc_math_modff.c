#include "craft_math.h"
#include "exact_priv.h"

float sc_math_modff(float x, float *iptr) {
    uint32_t u = sc_f32_to_bits(x);
    uint32_t sign = u & SC_F32_SIGN_MASK;
    int e = (int)((u >> 23) & 0xFFu) - 127;
    uint32_t mask;
    float ip;

    if (sc_f32_isnan(u)) {
        if (iptr) *iptr = x;
        return x;
    }
    if (e >= 23) {
        if (iptr) *iptr = x;
        return sc_bits_to_f32(sign);
    }
    if (e < 0) {
        if (iptr) *iptr = sc_bits_to_f32(sign);
        return x;
    }
    mask = SC_F32_MANT_MASK >> e;
    if ((u & mask) == 0) {
        if (iptr) *iptr = x;
        return sc_bits_to_f32(sign);
    }
    ip = sc_bits_to_f32(u & ~mask);
    if (iptr) *iptr = ip;
    return x - ip;
}
