#include "safec_math.h"
#include "exact_priv.h"

float sc_math_fabsf(float x) {
    return sc_bits_to_f32(sc_f32_to_bits(x) & ~SC_F32_SIGN_MASK);
}
