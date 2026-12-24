#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "craft_math.h"

static uint64_t f64_bits(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static uint32_t f32_bits(float x) {
    uint32_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static uint64_t ord64(double x) {
    uint64_t u = f64_bits(x);
    return (u >> 63) ? ~u : (u | UINT64_C(0x8000000000000000));
}

static uint32_t ord32(float x) {
    uint32_t u = f32_bits(x);
    return (u >> 31) ? ~u : (u | UINT32_C(0x80000000));
}

static uint64_t d64(double a, double b) {
    uint64_t x, y;
    if (isnan(a) && isnan(b)) return 0;
    if (a == 0.0 && b == 0.0) return f64_bits(a) == f64_bits(b) ? 0 : 1;
    x = ord64(a);
    y = ord64(b);
    return x > y ? x - y : y - x;
}

static uint32_t d32(float a, float b) {
    uint32_t x, y;
    if (isnan(a) && isnan(b)) return 0;
    if (a == 0.0f && b == 0.0f) return f32_bits(a) == f32_bits(b) ? 0 : 1;
    x = ord32(a);
    y = ord32(b);
    return x > y ? x - y : y - x;
}

static int near(double a, double b, double eps) {
    double d = a - b;
    if (d < 0.0) d = -d;
    return d <= eps;
}

static uint64_t rng_state = UINT64_C(0x9e3779b97f4a7c15);
static uint64_t rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}
static double rnd(void) {
    return (double)(int64_t)rng() / 9223372036854775808.0;
}

static void check_edges(void) {
    const double pi = 3.14159265358979323846;
    const double pinf = f64_bits(INFINITY) ? (double)INFINITY : 0.0;
    const double ninf = -INFINITY;
    const double nan = NAN;
    const double nz = -0.0;

    /* atan2 signed zeros and infinities */
    assert(f64_bits(sc_math_atan2(0.0, nz)) == f64_bits(pi));
    assert(f64_bits(sc_math_atan2(nz, nz)) == f64_bits(-pi));
    assert(f64_bits(sc_math_atan2(nz, 0.0)) == f64_bits(nz));
    assert(f64_bits(sc_math_atan2(nz, -1.0)) == f64_bits(-pi));
    assert(f64_bits(sc_math_atan2(0.0, -1.0)) == f64_bits(pi));
    assert(f64_bits(sc_math_atan2(1.0, 0.0)) == f64_bits(pi / 2.0));
    assert(f64_bits(sc_math_atan2(1.0, ninf)) == f64_bits(pi));

    /* pow Annex F special cases */
    assert(f64_bits(sc_math_pow(nz, -1.0)) == f64_bits(ninf));
    assert(f64_bits(sc_math_pow(nz, -2.0)) == f64_bits(pinf));
    assert(f64_bits(sc_math_pow(nz, 3.0)) == f64_bits(nz));
    assert(f64_bits(sc_math_pow(nz, 2.0)) == f64_bits(0.0));
    assert(sc_math_pow(-1.0, pinf) == 1.0);
    assert(sc_math_pow(-1.0, ninf) == 1.0);
    assert(sc_math_pow(-2.0, pinf) == pinf);
    assert(sc_math_pow(-2.0, ninf) == 0.0);
    assert(sc_math_pow(nz, pinf) == 0.0);
    assert(sc_math_pow(nz, ninf) == pinf);
    assert(sc_math_pow(-2.0, 3.0) == -8.0);
    assert(isnan(sc_math_pow(-2.0, 0.5)));
    assert(isnan(sc_math_pow(0.0, nan)));
    assert(sc_math_pow(nan, 0.0) == 1.0);
    assert(sc_math_pow(1.0, nan) == 1.0);

    /* f32 signed-zero cases */
    assert(f32_bits(sc_math_atan2f(0.0f, -0.0f)) == f32_bits((float)pi));
    assert(f32_bits(sc_math_atan2f(-0.0f, 0.0f)) == UINT32_C(0x80000000));
    assert(f32_bits(sc_math_atan2f(-0.0f, -1.0f)) == f32_bits(-(float)pi));

    /* huge finite trigonometric arguments use exact Payne-Hanek reduction */
    assert(d64(sc_math_sin(1e300), sin(1e300)) <= 4);
    assert(d64(sc_math_cos(1e300), cos(1e300)) <= 4);
    assert(d64(sc_math_sin(-2.3e250), sin(-2.3e250)) <= 4);
    assert(isnan(sc_math_sin(pinf)));
    assert(isnan(sc_math_cos(nan)));

    /* f32 hard-to-round exp: true result rounds to 0x430be8fb */
    {
        volatile float x = 4.941f;
        assert(f32_bits(sc_math_expf(x)) == UINT32_C(0x430be8fb));
    }
}

static void check_fuzz(void) {
    uint64_t max64 = 0;
    uint32_t max32 = 0;
    int i;

    for (i = 0; i < 2000; i++) {
        double x = rnd() * 50.0;
        double y = rnd() * 50.0;
        double p = exp(rnd() * 20.0);
        double e = rnd() * 20.0;
        double h1 = rnd() * 1e100, h2 = rnd() * 1e100;
        double u = (rnd() * 2.0 - 1.0) * 0.999999;
        double ab = exp(rnd() * 3.0);
        double ae = rnd() * 10.0;
        float fx = (float)(rnd() * 20.0);
        float fy = (float)(rnd() * 20.0);
        float fp = (float)exp(rnd() * 10.0);
        float fe = (float)(rnd() * 10.0);
        float fu = (float)((rnd() * 2.0 - 1.0) * 0.999);
        float fh1 = (float)(rnd() * 1e20), fh2 = (float)(rnd() * 1e20);

        (void)y;
        if (d64(sc_math_sin(x), sin(x)) > max64) max64 = d64(sc_math_sin(x), sin(x));
        if (d64(sc_math_cos(x), cos(x)) > max64) max64 = d64(sc_math_cos(x), cos(x));
        if (d64(sc_math_tan(x), tan(x)) > max64) max64 = d64(sc_math_tan(x), tan(x));
        if (d64(sc_math_atan(x), atan(x)) > max64) max64 = d64(sc_math_atan(x), atan(x));
        if (d64(sc_math_sinh(x), sinh(x)) > max64) max64 = d64(sc_math_sinh(x), sinh(x));
        if (d64(sc_math_cosh(x), cosh(x)) > max64) max64 = d64(sc_math_cosh(x), cosh(x));
        if (d64(sc_math_tanh(x), tanh(x)) > max64) max64 = d64(sc_math_tanh(x), tanh(x));
        if (d64(sc_math_exp(e), exp(e)) > max64) max64 = d64(sc_math_exp(e), exp(e));
        if (d64(sc_math_expm1(x), expm1(x)) > max64) max64 = d64(sc_math_expm1(x), expm1(x));
        if (d64(sc_math_log(p), log(p)) > max64) max64 = d64(sc_math_log(p), log(p));
        if (d64(sc_math_log2(p), log2(p)) > max64) max64 = d64(sc_math_log2(p), log2(p));
        if (d64(sc_math_log10(p), log10(p)) > max64) max64 = d64(sc_math_log10(p), log10(p));
        if (d64(sc_math_log1p(x * 0.1), log1p(x * 0.1)) > max64) max64 = d64(sc_math_log1p(x * 0.1), log1p(x * 0.1));
        if (d64(sc_math_asin(u), asin(u)) > max64) max64 = d64(sc_math_asin(u), asin(u));
        if (d64(sc_math_acos(u), acos(u)) > max64) max64 = d64(sc_math_acos(u), acos(u));
        if (d64(sc_math_atanh(u * 0.5), atanh(u * 0.5)) > max64) max64 = d64(sc_math_atanh(u * 0.5), atanh(u * 0.5));
        if (d64(sc_math_asinh(x), asinh(x)) > max64) max64 = d64(sc_math_asinh(x), asinh(x));
        if (d64(sc_math_acosh(1.0 + fabs(x) * 0.01), acosh(1.0 + fabs(x) * 0.01)) > max64)
            max64 = d64(sc_math_acosh(1.0 + fabs(x) * 0.01), acosh(1.0 + fabs(x) * 0.01));
        if (d64(sc_math_atan2(x, y), atan2(x, y)) > max64) max64 = d64(sc_math_atan2(x, y), atan2(x, y));
        if (d64(sc_math_hypot(h1, h2), hypot(h1, h2)) > max64) max64 = d64(sc_math_hypot(h1, h2), hypot(h1, h2));
        if (d64(sc_math_cbrt(x), cbrt(x)) > max64) max64 = d64(sc_math_cbrt(x), cbrt(x));
        if (d64(sc_math_exp2(e), exp2(e)) > max64) max64 = d64(sc_math_exp2(e), exp2(e));
        if (d64(sc_math_pow(ab, ae), pow(ab, ae)) > max64) max64 = d64(sc_math_pow(ab, ae), pow(ab, ae));

        if (d32(sc_math_sinf(fx), sinf(fx)) > max32) max32 = d32(sc_math_sinf(fx), sinf(fx));
        if (d32(sc_math_cosf(fx), cosf(fx)) > max32) max32 = d32(sc_math_cosf(fx), cosf(fx));
        if (d32(sc_math_tanf(fx), tanf(fx)) > max32) max32 = d32(sc_math_tanf(fx), tanf(fx));
        if (d32(sc_math_atanf(fx), atanf(fx)) > max32) max32 = d32(sc_math_atanf(fx), atanf(fx));
        if (d32(sc_math_sinhf(fx), sinhf(fx)) > max32) max32 = d32(sc_math_sinhf(fx), sinhf(fx));
        if (d32(sc_math_coshf(fx), coshf(fx)) > max32) max32 = d32(sc_math_coshf(fx), coshf(fx));
        if (d32(sc_math_tanhf(fx), tanhf(fx)) > max32) max32 = d32(sc_math_tanhf(fx), tanhf(fx));
        if (d32(sc_math_expf(fe), expf(fe)) > max32) max32 = d32(sc_math_expf(fe), expf(fe));
        if (d32(sc_math_expm1f(fx), expm1f(fx)) > max32) max32 = d32(sc_math_expm1f(fx), expm1f(fx));
        if (d32(sc_math_logf(fp), logf(fp)) > max32) max32 = d32(sc_math_logf(fp), logf(fp));
        if (d32(sc_math_log2f(fp), log2f(fp)) > max32) max32 = d32(sc_math_log2f(fp), log2f(fp));
        if (d32(sc_math_log10f(fp), log10f(fp)) > max32) max32 = d32(sc_math_log10f(fp), log10f(fp));
        if (d32(sc_math_log1pf(fx * 0.1f), log1pf(fx * 0.1f)) > max32) max32 = d32(sc_math_log1pf(fx * 0.1f), log1pf(fx * 0.1f));
        if (d32(sc_math_asinf(fu), asinf(fu)) > max32) max32 = d32(sc_math_asinf(fu), asinf(fu));
        if (d32(sc_math_acosf(fu), acosf(fu)) > max32) max32 = d32(sc_math_acosf(fu), acosf(fu));
        if (d32(sc_math_atanhf(fu * 0.5f), atanhf(fu * 0.5f)) > max32) max32 = d32(sc_math_atanhf(fu * 0.5f), atanhf(fu * 0.5f));
        if (d32(sc_math_asinhf(fx), asinhf(fx)) > max32) max32 = d32(sc_math_asinhf(fx), asinhf(fx));
        if (d32(sc_math_acoshf(1.0f + fabsf(fx) * 0.01f), acoshf(1.0f + fabsf(fx) * 0.01f)) > max32)
            max32 = d32(sc_math_acoshf(1.0f + fabsf(fx) * 0.01f), acoshf(1.0f + fabsf(fx) * 0.01f));
        if (d32(sc_math_atan2f(fx, fy), atan2f(fx, fy)) > max32) max32 = d32(sc_math_atan2f(fx, fy), atan2f(fx, fy));
        if (d32(sc_math_hypotf(fh1, fh2), hypotf(fh1, fh2)) > max32) max32 = d32(sc_math_hypotf(fh1, fh2), hypotf(fh1, fh2));
        if (d32(sc_math_cbrtf(fx), cbrtf(fx)) > max32) max32 = d32(sc_math_cbrtf(fx), cbrtf(fx));
        if (d32(sc_math_exp2f(fe), exp2f(fe)) > max32) max32 = d32(sc_math_exp2f(fe), exp2f(fe));
        if (d32(sc_math_powf(fx > 0.0f ? fx : -fx + 0.5f, fe * 0.1f),
                powf(fx > 0.0f ? fx : -fx + 0.5f, fe * 0.1f)) > max32)
            max32 = d32(sc_math_powf(fx > 0.0f ? fx : -fx + 0.5f, fe * 0.1f),
                        powf(fx > 0.0f ? fx : -fx + 0.5f, fe * 0.1f));
    }
    printf("core accuracy: max64=%llu ULP max32=%u ULP\n",
           (unsigned long long)max64, max32);
    assert(max64 <= 4);
    assert(max32 <= 2);
}

int main(void) {
    /* smoke checks retained from the original test_math_core suite */
    assert(near(sc_math_sin(0.0), 0.0, 1e-15));
    assert(near(sc_math_cos(0.0), 1.0, 1e-15));
    assert(near(sc_math_sin(1.5707963267948966), 1.0, 1e-14));
    assert(near(sc_math_cos(3.1415926535897932), -1.0, 1e-14));
    assert(near(sc_math_tan(0.7853981633974483), 1.0, 1e-14));
    assert(near(sc_math_atan(1.0), 0.7853981633974483, 1e-14));
    assert(near(sc_math_atan2(1.0, 1.0), 0.7853981633974483, 1e-14));
    assert(near(sc_math_asin(0.5), 0.5235987755982989, 1e-14));
    assert(near(sc_math_acos(0.5), 1.0471975511965979, 1e-14));
    assert(near(sc_math_exp(1.0), 2.7182818284590452, 1e-14));
    assert(near(sc_math_log(2.7182818284590452), 1.0, 1e-14));
    assert(near(sc_math_pow(2.0, 10.0), 1024.0, 1e-11));
    assert(near(sc_math_pow(-2.0, 3.0), -8.0, 1e-13));
    assert(near(sc_math_cbrt(27.0), 3.0, 1e-14));
    assert(near(sc_math_hypot(3.0, 4.0), 5.0, 1e-14));
    assert(near((double)sc_math_expf(1.0f), 2.7182818, 1e-6));
    check_edges();
    check_fuzz();
    puts("PASS test_math_core");
    return 0;
}
