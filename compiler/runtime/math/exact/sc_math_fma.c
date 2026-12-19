#include "safec_math.h"
#include "exact_priv.h"

/* Exact IEEE 754 binary64 fused multiply-add (x * y + z), portable C99.
 * Uses exact 128-bit product + 192-bit aligned add/sub + round-to-nearest-even. */

static void unpack_f64(uint64_t u, int *exp, uint64_t *sig) {
    int e = (int)((u >> 52) & 0x7FFu);
    uint64_t m = u & SC_F64_MANT_MASK;
    if (e == 0) {
        e = -1022;
        while ((m & (UINT64_C(1) << 52)) == 0) { m <<= 1; e--; }
    } else {
        m |= (UINT64_C(1) << 52);
        e -= 1023;
    }
    *exp = e;
    *sig = m;
}

/* Shift 128-bit (hi, lo) right by `sh` (0..128), returning sticky bit. */
static int shr128(uint64_t *hi, uint64_t *lo, int sh) {
    int sticky = 0;
    if (sh <= 0)
        return 0;
    if (sh >= 128) {
        sticky = (*hi != 0 || *lo != 0);
        *hi = 0;
        *lo = 0;
        return sticky;
    }
    if (sh >= 64) {
        int s = sh - 64;
        if (*lo != 0) sticky = 1;
        if (s > 0 && (*hi & ((UINT64_C(1) << s) - 1u))) sticky = 1;
        *lo = *hi >> s;
        *hi = 0;
        return sticky;
    }
    if (*lo & ((UINT64_C(1) << sh) - 1u)) sticky = 1;
    *lo = (*lo >> sh) | (*hi << (64 - sh));
    *hi >>= sh;
    return sticky;
}

double sc_math_fma(double x, double y, double z) {
    uint64_t ux = sc_f64_to_bits(x), uy = sc_f64_to_bits(y), uz = sc_f64_to_bits(z);
    uint64_t sx = ux & SC_F64_SIGN_MASK, sy = uy & SC_F64_SIGN_MASK, sz = uz & SC_F64_SIGN_MASK;
    uint64_t sp = sx ^ sy;
    int ex_raw = (int)((ux >> 52) & 0x7FFu);
    int ey_raw = (int)((uy >> 52) & 0x7FFu);
    int ez_raw = (int)((uz >> 52) & 0x7FFu);
    int ex, ey, ez, ep, er, diff, sticky = 0;
    uint64_t mx, my, mz, phi, plo, zhi, zlo, rhi, rlo;
    uint64_t sr;

    if (sc_f64_isnan(ux) || sc_f64_isnan(uy) || sc_f64_isnan(uz))
        return sc_bits_to_f64(SC_F64_QNAN);
    if (ex_raw == 0x7FF || ey_raw == 0x7FF || ez_raw == 0x7FF)
        return x * y + z;
    if ((ux & ~SC_F64_SIGN_MASK) == 0 || (uy & ~SC_F64_SIGN_MASK) == 0) {
        if ((uz & ~SC_F64_SIGN_MASK) == 0)
            return sc_bits_to_f64(sp & sz); /* (-0)+(-0)=-0, else +0 */
        return z;
    }

    unpack_f64(ux, &ex, &mx);
    unpack_f64(uy, &ey, &my);
    /* Product mx * my has 105 or 106 bits (bit 104 or 105 set).
     * Shift left so bit 125 is the leading 1 (leaving 2 bits headroom at top). */
    sc_mul64_128(mx, my, &phi, &plo);
    ep = ex + ey;
    /* mx, my have bit 52 set -> product bit 104 or 105 set (phi bit 40 or 41). */
    if (phi & (UINT64_C(1) << 41)) {
        phi = (phi << 20) | (plo >> 44);
        plo <<= 20;
        ep++;
    } else {
        phi = (phi << 21) | (plo >> 43);
        plo <<= 21;
    }
    /* Now product has implicit 1 at bit 125 (phi bit 61). */

    if ((uz & ~SC_F64_SIGN_MASK) == 0) {
        uint64_t sig = phi >> 7;
        sticky = ((phi & 0x7Fu) != 0 || plo != 0);
        return sc_pack_f64(sp, ep, sig, sticky);
    }

    unpack_f64(uz, &ez, &mz);
    /* Put mz with implicit 1 at bit 125 (zhi bit 61). */
    zhi = mz << 9;
    zlo = 0;

    if (ep >= ez) {
        er = ep;
        diff = ep - ez;
        sticky = shr128(&zhi, &zlo, diff);
        sr = sp;
    } else {
        er = ez;
        diff = ez - ep;
        sticky = shr128(&phi, &plo, diff);
        sr = sz;
        /* Swap so (phi, plo) is the larger magnitude with sign sr. */
        {
            uint64_t th = phi, tl = plo, ts = sp;
            phi = zhi; plo = zlo; sp = sz;
            zhi = th;  zlo = tl;  sz = ts;
        }
    }

    if (sp == sz) {
        rlo = plo + zlo;
        rhi = phi + zhi + (rlo < plo ? 1u : 0u);
    } else {
        /* Subtract smaller (zhi, zlo, sticky) from larger (phi, plo). */
        int cmp = (phi > zhi) ? 1 : (phi < zhi) ? -1 : (plo > zlo) ? 1 : (plo < zlo) ? -1 : (sticky ? -1 : 0);
        if (cmp == 0)
            return sc_bits_to_f64(0); /* exact cancellation -> +0.0 in RNE */
        if (cmp < 0) {
            uint64_t th = phi, tl = plo;
            phi = zhi; plo = zlo;
            zhi = th;  zlo = tl;
            sr = sz;
            sticky = -sticky; /* sticky was on the larger side? No, only smaller was shifted. */
        }
        /* Borrow if sticky > 0 on subtrahend. */
        {
            uint64_t borrow = (sticky > 0) ? 1u : 0u;
            uint64_t b1 = (plo < zlo) ? 1u : 0u;
            uint64_t dlo = plo - zlo;
            uint64_t b2 = (dlo < borrow) ? 1u : 0u;
            rlo = dlo - borrow;
            rhi = phi - zhi - b1 - b2;
            sticky = (sticky != 0) ? 1 : 0;
        }
    }

    if (rhi == 0 && rlo == 0)
        return sc_bits_to_f64(0);

    /* Normalize (rhi, rlo) so bit 125 (rhi bit 61) is the leading 1. */
    while (rhi >= (UINT64_C(1) << 62)) {
        sticky |= (int)(rlo & 1u);
        rlo = (rlo >> 1) | (rhi << 63);
        rhi >>= 1;
        er++;
    }
    while (rhi < (UINT64_C(1) << 61)) {
        rhi = (rhi << 1) | (rlo >> 63);
        rlo <<= 1;
        er--;
    }

    {
        uint64_t sig = rhi >> 7;
        sticky |= ((rhi & 0x7Fu) != 0 || rlo != 0);
        return sc_pack_f64(sr, er, sig, sticky);
    }
}
