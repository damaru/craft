#include "safec_math.h"
#include "exact_priv.h"

float sc_math_fmaxf(float x, float y) {
    uint32_t ux = sc_f32_to_bits(x);
    uint32_t uy = sc_f32_to_bits(y);

    if (sc_f32_isnan(ux)) return y;
    if (sc_f32_isnan(uy)) return x;
    if (x == 0.0f && y == 0.0f)
        return (ux & SC_F32_SIGN_MASK) ? y : x;
    return x > y ? x : y;
}
