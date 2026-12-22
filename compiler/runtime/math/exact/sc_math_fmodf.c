#include "craft_math.h"
#include "exact_priv.h"

float sc_math_fmodf(float x, float y) {
    uint32_t ux = sc_f32_to_bits(x);
    uint32_t uy = sc_f32_to_bits(y);
    uint32_t sx = ux & SC_F32_SIGN_MASK;
    int ex = (int)((ux >> 23) & 0xFFu);
    int ey = (int)((uy >> 23) & 0xFFu);
    uint32_t mx, my;

    ux &= ~SC_F32_SIGN_MASK;
    uy &= ~SC_F32_SIGN_MASK;
    if (uy == 0 || ex == 0xFF || sc_f32_isnan(uy))
        return sc_bits_to_f32(SC_F32_QNAN);
    if (ux < uy)
        return x;
    if (ux == uy)
        return sc_bits_to_f32(sx);

    if (ex == 0) {
        mx = ux;
        ex = -126;
        while ((mx & (UINT32_C(1) << 23)) == 0) { mx <<= 1; ex--; }
    } else {
        mx = (ux & SC_F32_MANT_MASK) | (UINT32_C(1) << 23);
        ex -= 127;
    }
    if (ey == 0) {
        my = uy;
        ey = -126;
        while ((my & (UINT32_C(1) << 23)) == 0) { my <<= 1; ey--; }
    } else {
        my = (uy & SC_F32_MANT_MASK) | (UINT32_C(1) << 23);
        ey -= 127;
    }

    while (ex > ey) {
        if (mx >= my)
            mx -= my;
        mx <<= 1;
        ex--;
    }
    if (mx >= my)
        mx -= my;
    if (mx == 0)
        return sc_bits_to_f32(sx);
    return sc_pack_f32(sx, ex, mx << 2, 0);
}
