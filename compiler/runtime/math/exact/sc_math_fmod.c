#include "craft_math.h"
#include "exact_priv.h"

double sc_math_fmod(double x, double y) {
    uint64_t ux = sc_f64_to_bits(x);
    uint64_t uy = sc_f64_to_bits(y);
    uint64_t sx = ux & SC_F64_SIGN_MASK;
    int ex = (int)((ux >> 52) & 0x7FFu);
    int ey = (int)((uy >> 52) & 0x7FFu);
    uint64_t mx, my;

    ux &= ~SC_F64_SIGN_MASK;
    uy &= ~SC_F64_SIGN_MASK;
    if (uy == 0 || ex == 0x7FF || sc_f64_isnan(uy))
        return sc_bits_to_f64(SC_F64_QNAN);
    if (ux < uy)
        return x;
    if (ux == uy)
        return sc_bits_to_f64(sx);

    if (ex == 0) {
        mx = ux;
        ex = -1022;
        while ((mx & (UINT64_C(1) << 52)) == 0) { mx <<= 1; ex--; }
    } else {
        mx = (ux & SC_F64_MANT_MASK) | (UINT64_C(1) << 52);
        ex -= 1023;
    }
    if (ey == 0) {
        my = uy;
        ey = -1022;
        while ((my & (UINT64_C(1) << 52)) == 0) { my <<= 1; ey--; }
    } else {
        my = (uy & SC_F64_MANT_MASK) | (UINT64_C(1) << 52);
        ey -= 1023;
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
        return sc_bits_to_f64(sx);
    return sc_pack_f64(sx, ex, mx << 2, 0);
}
