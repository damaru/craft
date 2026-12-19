#include "safec_math.h"
#include "exact_priv.h"

float sc_math_frexpf(float x, int *exp) {
    uint32_t u = sc_f32_to_bits(x);
    int e = (int)((u >> 23) & 0xFFu);

    if (e == 0) {
        if ((u & ~SC_F32_SIGN_MASK) == 0) {
            if (exp) *exp = 0;
            return x;
        }
        u = sc_f32_to_bits(x * sc_bits_to_f32(UINT32_C(0x4F800000))); /* 2^32 */
        e = (int)((u >> 23) & 0xFFu) - 32;
    } else if (e == 0xFF) {
        if (exp) *exp = 0;
        return x;
    }
    if (exp) *exp = e - 126;
    u = (u & ~SC_F32_EXP_MASK) | UINT32_C(0x3F000000);
    return sc_bits_to_f32(u);
}
