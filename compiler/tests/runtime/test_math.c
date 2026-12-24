#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <fenv.h>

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

static void eq64(const char *tag, double got, double want) {
    if (isnan(want)) {
        assert(isnan(got));
        return;
    }
    if (f64_bits(got) != f64_bits(want)) {
        fprintf(stderr, "FAIL %s: got=0x%016llx (%.17g) want=0x%016llx (%.17g)\n",
                tag, (unsigned long long)f64_bits(got), got,
                (unsigned long long)f64_bits(want), want);
        assert(0);
    }
}

static void eq32(const char *tag, float got, float want) {
    if (isnan(want)) {
        assert(isnan(got));
        return;
    }
    if (f32_bits(got) != f32_bits(want)) {
        fprintf(stderr, "FAIL %s: got=0x%08x (%.9g) want=0x%08x (%.9g)\n",
                tag, f32_bits(got), (double)got, f32_bits(want), (double)want);
        assert(0);
    }
}

static void test_exact_f64(void) {
    const double vals[] = {
        0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 1.5, -1.5, 2.5, -2.5,
        0.25, -0.25, 0.75, -0.75, 2.0, 3.0, 4.0, 9.0, 10.0,
        1e-308, 5e-324, 2.2250738585072014e-308, 1.7976931348623157e308,
        4503599627370495.5, -4503599627370495.5, 4503599627370496.0,
        INFINITY, -INFINITY, NAN
    };
    size_t n = sizeof vals / sizeof vals[0], i, j;

    for (i = 0; i < n; i++) {
        double x = vals[i];
        int e1 = 0, e2 = 0;
        double ip1 = 0.0, ip2 = 0.0;

        eq64("fabs", sc_math_fabs(x), fabs(x));
        eq64("trunc", sc_math_trunc(x), trunc(x));
        eq64("floor", sc_math_floor(x), floor(x));
        eq64("ceil", sc_math_ceil(x), ceil(x));
        eq64("round", sc_math_round(x), round(x));
        eq64("sqrt", sc_math_sqrt(x), sqrt(x));
        eq64("frexp", sc_math_frexp(x, &e1), frexp(x, &e2));
        if (isfinite(x))
            assert(e1 == e2);
        eq64("modf", sc_math_modf(x, &ip1), modf(x, &ip2));
        eq64("modf.iptr", ip1, ip2);
        eq64("ldexp+3", sc_math_ldexp(x, 3), ldexp(x, 3));
        eq64("ldexp-10", sc_math_ldexp(x, -10), ldexp(x, -10));
        eq64("ldexp-1074", sc_math_ldexp(x, -1074), ldexp(x, -1074));

        for (j = 0; j < n; j++) {
            double y = vals[j];
            eq64("copysign", sc_math_copysign(x, y), copysign(x, y));
            eq64("fmin", sc_math_fmin(x, y), fmin(x, y));
            eq64("fmax", sc_math_fmax(x, y), fmax(x, y));
            eq64("fmod", sc_math_fmod(x, y), fmod(x, y));
        }
    }

    /* round_even ties-to-even checks */
    eq64("round_even(0.5)", sc_math_round_even(0.5), 0.0);
    eq64("round_even(-0.5)", sc_math_round_even(-0.5), -0.0);
    eq64("round_even(1.5)", sc_math_round_even(1.5), 2.0);
    eq64("round_even(2.5)", sc_math_round_even(2.5), 2.0);
    eq64("round_even(3.5)", sc_math_round_even(3.5), 4.0);
    eq64("round_even(-2.5)", sc_math_round_even(-2.5), -2.0);

    /* Exact FMA checks including cancellation & rounding */
    eq64("fma1", sc_math_fma(1.0 + 1e-10, 1.0 - 1e-10, -1.0), fma(1.0 + 1e-10, 1.0 - 1e-10, -1.0));
    eq64("fma2", sc_math_fma(1e308, 2.0, -1e308), fma(1e308, 2.0, -1e308));
    eq64("fma3", sc_math_fma(3.0, 4.0, -12.0), fma(3.0, 4.0, -12.0));
    eq64("fma4", sc_math_fma(-0.0, 1.0, -0.0), fma(-0.0, 1.0, -0.0));
    eq64("fma5", sc_math_fma(1.0, 1.0, 1e-16), fma(1.0, 1.0, 1e-16));
    eq64("fma6", sc_math_fma(1.0000000000000002, 1.0000000000000002, -1.0),
                 fma(1.0000000000000002, 1.0000000000000002, -1.0));
}

static void test_exact_f32(void) {
    const float vals[] = {
        0.0f, -0.0f, 1.0f, -1.0f, 0.5f, -0.5f, 1.5f, -1.5f, 2.5f, -2.5f,
        2.0f, 3.0f, 4.0f, 9.0f, 1e-38f, 1.40129846e-45f, 3.40282347e38f,
        INFINITY, -INFINITY, NAN
    };
    size_t n = sizeof vals / sizeof vals[0], i, j;

    for (i = 0; i < n; i++) {
        float x = vals[i];
        int e1 = 0, e2 = 0;
        float ip1 = 0.0f, ip2 = 0.0f;

        eq32("fabsf", sc_math_fabsf(x), fabsf(x));
        eq32("truncf", sc_math_truncf(x), truncf(x));
        eq32("floorf", sc_math_floorf(x), floorf(x));
        eq32("ceilf", sc_math_ceilf(x), ceilf(x));
        eq32("roundf", sc_math_roundf(x), roundf(x));
        eq32("sqrtf", sc_math_sqrtf(x), sqrtf(x));
        eq32("frexpf", sc_math_frexpf(x, &e1), frexpf(x, &e2));
        if (isfinite(x))
            assert(e1 == e2);
        eq32("modff", sc_math_modff(x, &ip1), modff(x, &ip2));
        eq32("modff.iptr", ip1, ip2);
        eq32("ldexpf+3", sc_math_ldexpf(x, 3), ldexpf(x, 3));
        eq32("ldexpf-149", sc_math_ldexpf(x, -149), ldexpf(x, -149));

        for (j = 0; j < n; j++) {
            float y = vals[j];
            eq32("copysignf", sc_math_copysignf(x, y), copysignf(x, y));
            eq32("fminf", sc_math_fminf(x, y), fminf(x, y));
            eq32("fmaxf", sc_math_fmaxf(x, y), fmaxf(x, y));
            eq32("fmodf", sc_math_fmodf(x, y), fmodf(x, y));
        }
    }

    eq32("round_evenf(0.5)", sc_math_round_evenf(0.5f), 0.0f);
    eq32("round_evenf(2.5)", sc_math_round_evenf(2.5f), 2.0f);
    eq32("round_evenf(3.5)", sc_math_round_evenf(3.5f), 4.0f);
    eq32("fmaf1", sc_math_fmaf(1.0001f, 0.9999f, -1.0f), fmaf(1.0001f, 0.9999f, -1.0f));
}

static void test_system_forwarders(void) {
    eq64("sin", sc_math_sin(1.25), sin(1.25));
    eq64("cos", sc_math_cos(1.25), cos(1.25));
    eq64("tan", sc_math_tan(0.5), tan(0.5));
    eq64("exp", sc_math_exp(1.5), exp(1.5));
    eq64("log", sc_math_log(2.5), log(2.5));
    eq64("pow", sc_math_pow(2.0, 10.0), pow(2.0, 10.0));
    eq64("hypot", sc_math_hypot(3.0, 4.0), hypot(3.0, 4.0));
    eq32("sinf", sc_math_sinf(1.25f), sinf(1.25f));
    eq32("expf", sc_math_expf(1.5f), expf(1.5f));
    eq32("powf", sc_math_powf(2.0f, 10.0f), powf(2.0f, 10.0f));
}

static void test_round_mode_and_edges(void) {
    int e = -1;
    double ip = 0.0, fp;

    assert(sc_math_frexp(0.0, &e) == 0.0 && e == 0);
    assert(sc_math_frexp(-0.0, &e) == -0.0 && e == 0);
    assert(sc_math_frexp(INFINITY, &e) == INFINITY && e == 0);
    assert(sc_math_frexp(-INFINITY, &e) == -INFINITY && e == 0);
    assert(isnan(sc_math_frexp(NAN, &e)) && e == 0);

    fp = sc_math_modf(INFINITY, &ip);
    assert(fp == 0.0 && ip == INFINITY && !signbit(fp));
    fp = sc_math_modf(-INFINITY, &ip);
    assert(fp == -0.0 && ip == -INFINITY && signbit(fp));
    assert(sc_math_fmod(2.0, INFINITY) == 2.0);
    assert(isnan(sc_math_fmod(2.0, 0.0)));
    assert(f64_bits(sc_math_fmin(-0.0, 0.0)) == f64_bits(-0.0));
    assert(f64_bits(sc_math_fmax(-0.0, 0.0)) == f64_bits(0.0));
    assert(sc_math_fmin(NAN, 2.0) == 2.0);
    assert(sc_math_fmax(2.0, NAN) == 2.0);
    assert(sc_math_fma(1e308, 2.0, -1e308) == 1e308);

    /* round_even is exact ties-to-even independent of the FPU rounding mode. */
    assert(fesetround(FE_UPWARD) == 0);
    eq64("round_even-up-2.5", sc_math_round_even(2.5), 2.0);
    eq64("round_even-up--2.5", sc_math_round_even(-2.5), -2.0);
    eq32("round_evenf-up-2.5", sc_math_round_evenf(2.5f), 2.0f);
    assert(fesetround(FE_TONEAREST) == 0);
}

int main(void) {
    test_exact_f64();
    test_exact_f32();
    test_system_forwarders();
    test_round_mode_and_edges();
    puts("PASS test_math");
    return 0;
}
