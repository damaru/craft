#include "craft_math.h"
#include "exact_priv.h"

float sc_math_copysignf(float x, float y) {
    uint32_t ux = sc_f32_to_bits(x) & ~SC_F32_SIGN_MASK;
    uint32_t sy = sc_f32_to_bits(y) & SC_F32_SIGN_MASK;
    return sc_bits_to_f32(ux | sy);
}
