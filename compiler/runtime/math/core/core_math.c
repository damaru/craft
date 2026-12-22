/* Pure standalone C99 deterministic transcendental math binding
 * (libsc_math_core.a; ISS-758, spec/bindings.md §5).
 * Compiled with -ffp-contract=off -fno-builtin; zero libm dependency. */

#include <stdint.h>
#include <string.h>
#include "craft_math.h"

static uint64_t d2u(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static double u2d(uint64_t u) {
    double x;
    memcpy(&x, &u, sizeof x);
    return x;
}

static int d_isnan(double x) { return x != x; }
static int d_isinf(double x) {
    uint64_t u = d2u(x) & UINT64_C(0x7FFFFFFFFFFFFFFF);
    return u == UINT64_C(0x7FF0000000000000);
}
static double d_nan(void) { return u2d(UINT64_C(0x7FF8000000000000)); }
static double d_inf(void) { return u2d(UINT64_C(0x7FF0000000000000)); }

static double d_abs(double x) { return u2d(d2u(x) & UINT64_C(0x7FFFFFFFFFFFFFFF)); }

static double d_sqrt(double x) {
    uint64_t u;
    double g;
    int i;
    if (d_isnan(x) || x < 0.0) return d_nan();
    if (x == 0.0 || d_isinf(x)) return x;
    u = d2u(x);
    u = (u >> 1) + (UINT64_C(0x3FF0000000000000) >> 1);
    g = u2d(u);
    for (i = 0; i < 8; i++)
        g = 0.5 * (g + x / g);
    return g;
}

static double d_floor_int(double x) {
    if (d_isnan(x) || d_isinf(x) || d_abs(x) >= 4503599627370496.0)
        return x;
    {
        int64_t k = (int64_t)x;
        double d = (double)k;
        return d > x ? d - 1.0 : d;
    }
}

static double d_ldexp_int(double x, int n) {
    if (x == 0.0 || d_isnan(x) || d_isinf(x) || n == 0)
        return x;
    while (n > 1023) { x *= u2d(UINT64_C(0x7FE0000000000000)); n -= 1023; }
    while (n < -1022) { x *= u2d(UINT64_C(0x0010000000000000)); n += 1022; }
    if (n > 0)
        x *= u2d((uint64_t)(n + 1023) << 52);
    else if (n < 0)
        x *= u2d((uint64_t)(n + 1023) << 52);
    return x;
}

/* ---- exp / exp2 / expm1 ---- */

static const double LN2_HI = 6.93147180369123816490e-01;
static const double LN2_LO = 1.90821492927058770002e-10;
static const double INV_LN2 = 1.44269504088896338700e+00;

double sc_math_exp(double x) {
    int k;
    double r, r2, p, y;
    if (d_isnan(x)) return x;
    if (x > 709.782712893384) return d_inf();
    if (x < -745.1332191019412) return 0.0;
    if (x == 0.0) return 1.0;
    k = (int)(x * INV_LN2 + (x >= 0.0 ? 0.5 : -0.5));
    r = (x - (double)k * LN2_HI) - (double)k * LN2_LO;
    r2 = r * r;
    p = 1.0 + r * (1.0 + r * (0.5 + r * (1.0/6.0 + r * (1.0/24.0 + r * (1.0/120.0
        + r * (1.0/720.0 + r * (1.0/5040.0 + r * (1.0/40320.0
        + r * (1.0/362880.0 + r * (1.0/3628800.0 + r * (1.0/39916800.0)))))))))));
    (void)r2;
    y = d_ldexp_int(p, k);
    return y;
}

double sc_math_exp2(double x) {
    if (d_isnan(x)) return x;
    if (x >= 1024.0) return d_inf();
    if (x < -1075.0) return 0.0;
    if (x == 0.0) return 1.0;
    return sc_math_exp(x * (LN2_HI + LN2_LO));
}

double sc_math_expm1(double x) {
    if (d_isnan(x)) return x;
    if (x == 0.0) return x;
    if (d_abs(x) < 1e-5) {
        return x * (1.0 + x * (0.5 + x * (1.0/6.0 + x * (1.0/24.0 + x * (1.0/120.0)))));
    }
    return sc_math_exp(x) - 1.0;
}

/* ---- log / log2 / log10 / log1p ---- */

double sc_math_log(double x) {
    uint64_t u;
    int e;
    double m, s, s2, term, sum;
    int i;
    if (d_isnan(x)) return x;
    if (x < 0.0) return d_nan();
    if (x == 0.0) return -d_inf();
    if (d_isinf(x)) return d_inf();
    if (x == 1.0) return 0.0;
    u = d2u(x);
    e = (int)((u >> 52) & 0x7FFu) - 1023;
    if (e == -1023) {
        x *= 4503599627370496.0;
        u = d2u(x);
        e = (int)((u >> 52) & 0x7FFu) - 1023 - 52;
    }
    m = u2d((u & UINT64_C(0x000FFFFFFFFFFFFF)) | UINT64_C(0x3FF0000000000000));
    if (m > 1.4142135623730951) {
        m *= 0.5;
        e += 1;
    }
    s = (m - 1.0) / (m + 1.0);
    s2 = s * s;
    sum = s;
    term = s;
    for (i = 3; i <= 25; i += 2) {
        term *= s2;
        sum += term / (double)i;
    }
    return 2.0 * sum + (double)e * LN2_HI + (double)e * LN2_LO;
}

double sc_math_log2(double x) {
    return sc_math_log(x) * INV_LN2;
}

double sc_math_log10(double x) {
    return sc_math_log(x) * 0.43429448190325182765;
}

double sc_math_log1p(double x) {
    if (d_isnan(x)) return x;
    if (x < -1.0) return d_nan();
    if (x == -1.0) return -d_inf();
    if (x == 0.0) return x;
    if (d_abs(x) < 1e-5) {
        return x * (1.0 - x * (0.5 - x * (1.0/3.0 - x * (0.25 - x * 0.2))));
    }
    return sc_math_log(1.0 + x);
}

/* ---- trig: sin / cos / tan ---- */

static const double PI_2_HI = 1.57079632673412561417e+00;
static const double PI_2_LO = 6.07710050650619224932e-11;
static const double INV_PI_2 = 6.36619772367581382433e-01;
static const double PI_VAL = 3.14159265358979323846;
static const double PI_2_VAL = 1.57079632679489661923;

static double poly_sin(double r) {
    double r2 = r * r;
    return r * (1.0 + r2 * (-1.0/6.0 + r2 * (1.0/120.0 + r2 * (-1.0/5040.0
        + r2 * (1.0/362880.0 + r2 * (-1.0/39916800.0 + r2 * (1.0/6227020800.0
        + r2 * (-1.0/1307674368000.0))))))));
}

static double poly_cos(double r) {
    double r2 = r * r;
    return 1.0 + r2 * (-0.5 + r2 * (1.0/24.0 + r2 * (-1.0/720.0
        + r2 * (1.0/40320.0 + r2 * (-1.0/3628800.0 + r2 * (1.0/479001600.0
        + r2 * (-1.0/87178291200.0)))))));
}

double sc_math_sin(double x) {
    int64_t q;
    double r;
    if (d_isnan(x) || d_isinf(x)) return d_nan();
    if (x == 0.0) return x;
    q = (int64_t)(x * INV_PI_2 + (x >= 0.0 ? 0.5 : -0.5));
    r = (x - (double)q * PI_2_HI) - (double)q * PI_2_LO;
    switch (q & 3) {
    case 0: return poly_sin(r);
    case 1: return poly_cos(r);
    case 2: return -poly_sin(r);
    default: return -poly_cos(r);
    }
}

double sc_math_cos(double x) {
    int64_t q;
    double r;
    if (d_isnan(x) || d_isinf(x)) return d_nan();
    if (x == 0.0) return 1.0;
    q = (int64_t)(x * INV_PI_2 + (x >= 0.0 ? 0.5 : -0.5));
    r = (x - (double)q * PI_2_HI) - (double)q * PI_2_LO;
    switch (q & 3) {
    case 0: return poly_cos(r);
    case 1: return -poly_sin(r);
    case 2: return -poly_cos(r);
    default: return poly_sin(r);
    }
}

double sc_math_tan(double x) {
    double s, c;
    if (d_isnan(x) || d_isinf(x)) return d_nan();
    if (x == 0.0) return x;
    s = sc_math_sin(x);
    c = sc_math_cos(x);
    return s / c;
}

/* ---- inverse trig: atan / atan2 / asin / acos ---- */

static double atan_small(double x) {
    double x2 = x * x, sum = x, term = x;
    int i;
    for (i = 3; i <= 35; i += 2) {
        term = -term * x2;
        sum += term / (double)i;
    }
    return sum;
}

double sc_math_atan(double x) {
    double ax, r;
    if (d_isnan(x)) return x;
    if (x == 0.0) return x;
    ax = d_abs(x);
    if (d_isinf(x)) return x > 0.0 ? PI_2_VAL : -PI_2_VAL;
    if (ax > 2.414213562373095)
        r = PI_2_VAL - atan_small(1.0 / ax);
    else if (ax > 0.41421356237309503)
        r = (PI_2_VAL * 0.5) + atan_small((ax - 1.0) / (ax + 1.0));
    else
        r = atan_small(ax);
    return x < 0.0 ? -r : r;
}

double sc_math_atan2(double y, double x) {
    if (d_isnan(x) || d_isnan(y)) return d_nan();
    if (x > 0.0) return sc_math_atan(y / x);
    if (x < 0.0) return y >= 0.0 ? sc_math_atan(y / x) + PI_VAL : sc_math_atan(y / x) - PI_VAL;
    if (y > 0.0) return PI_2_VAL;
    if (y < 0.0) return -PI_2_VAL;
    return 0.0;
}

double sc_math_asin(double x) {
    if (d_isnan(x) || x < -1.0 || x > 1.0) return d_nan();
    if (x == 1.0) return PI_2_VAL;
    if (x == -1.0) return -PI_2_VAL;
    return sc_math_atan(x / d_sqrt(1.0 - x * x));
}

double sc_math_acos(double x) {
    if (d_isnan(x) || x < -1.0 || x > 1.0) return d_nan();
    return PI_2_VAL - sc_math_asin(x);
}

/* ---- hyperbolic ---- */

double sc_math_sinh(double x) {
    double e;
    if (d_isnan(x) || d_isinf(x) || x == 0.0) return x;
    if (d_abs(x) < 1e-4) return x + x * x * x / 6.0;
    e = sc_math_exp(x);
    return 0.5 * (e - 1.0 / e);
}

double sc_math_cosh(double x) {
    double e;
    if (d_isnan(x)) return x;
    if (d_isinf(x)) return d_inf();
    e = sc_math_exp(d_abs(x));
    return 0.5 * (e + 1.0 / e);
}

double sc_math_tanh(double x) {
    double e2;
    if (d_isnan(x)) return x;
    if (x > 20.0) return 1.0;
    if (x < -20.0) return -1.0;
    if (x == 0.0) return x;
    e2 = sc_math_exp(2.0 * x);
    return (e2 - 1.0) / (e2 + 1.0);
}

double sc_math_asinh(double x) {
    double ax;
    if (d_isnan(x) || d_isinf(x) || x == 0.0) return x;
    ax = d_abs(x);
    return x < 0.0 ? -sc_math_log(ax + d_sqrt(ax * ax + 1.0))
                   :  sc_math_log(ax + d_sqrt(ax * ax + 1.0));
}

double sc_math_acosh(double x) {
    if (d_isnan(x) || x < 1.0) return d_nan();
    if (d_isinf(x)) return d_inf();
    return sc_math_log(x + d_sqrt(x * x - 1.0));
}

double sc_math_atanh(double x) {
    if (d_isnan(x) || x < -1.0 || x > 1.0) return d_nan();
    if (x == 1.0) return d_inf();
    if (x == -1.0) return -d_inf();
    if (x == 0.0) return x;
    return 0.5 * sc_math_log((1.0 + x) / (1.0 - x));
}

/* ---- pow / cbrt / hypot ---- */

double sc_math_pow(double x, double y) {
    if (y == 0.0 || x == 1.0) return 1.0;
    if (d_isnan(x) || d_isnan(y)) return d_nan();
    if (x == 0.0) return y > 0.0 ? 0.0 : d_inf();
    if (x < 0.0) {
        double fy = d_floor_int(y);
        if (fy != y) return d_nan();
        {
            double r = sc_math_exp(y * sc_math_log(-x));
            int64_t iy = (int64_t)fy;
            return (iy & 1) ? -r : r;
        }
    }
    return sc_math_exp(y * sc_math_log(x));
}

double sc_math_cbrt(double x) {
    double ax, g;
    int i;
    if (d_isnan(x) || d_isinf(x) || x == 0.0) return x;
    ax = d_abs(x);
    g = sc_math_exp(sc_math_log(ax) / 3.0);
    for (i = 0; i < 4; i++)
        g = (2.0 * g + ax / (g * g)) / 3.0;
    return x < 0.0 ? -g : g;
}

double sc_math_hypot(double x, double y) {
    double ax, ay, r;
    if (d_isinf(x) || d_isinf(y)) return d_inf();
    if (d_isnan(x) || d_isnan(y)) return d_nan();
    ax = d_abs(x);
    ay = d_abs(y);
    if (ax < ay) { double t = ax; ax = ay; ay = t; }
    if (ax == 0.0) return 0.0;
    r = ay / ax;
    return ax * d_sqrt(1.0 + r * r);
}

/* ---- single-precision wrappers (computed in double, single rounding) ---- */

float sc_math_sinf(float x)   { return (float)sc_math_sin((double)x); }
float sc_math_cosf(float x)   { return (float)sc_math_cos((double)x); }
float sc_math_tanf(float x)   { return (float)sc_math_tan((double)x); }
float sc_math_asinf(float x)  { return (float)sc_math_asin((double)x); }
float sc_math_acosf(float x)  { return (float)sc_math_acos((double)x); }
float sc_math_atanf(float x)  { return (float)sc_math_atan((double)x); }
float sc_math_atan2f(float y, float x) { return (float)sc_math_atan2((double)y, (double)x); }
float sc_math_sinhf(float x)  { return (float)sc_math_sinh((double)x); }
float sc_math_coshf(float x)  { return (float)sc_math_cosh((double)x); }
float sc_math_tanhf(float x)  { return (float)sc_math_tanh((double)x); }
float sc_math_asinhf(float x) { return (float)sc_math_asinh((double)x); }
float sc_math_acoshf(float x) { return (float)sc_math_acosh((double)x); }
float sc_math_atanhf(float x) { return (float)sc_math_atanh((double)x); }
float sc_math_expf(float x)   { return (float)sc_math_exp((double)x); }
float sc_math_exp2f(float x)  { return (float)sc_math_exp2((double)x); }
float sc_math_expm1f(float x) { return (float)sc_math_expm1((double)x); }
float sc_math_logf(float x)   { return (float)sc_math_log((double)x); }
float sc_math_log2f(float x)  { return (float)sc_math_log2((double)x); }
float sc_math_log10f(float x) { return (float)sc_math_log10((double)x); }
float sc_math_log1pf(float x) { return (float)sc_math_log1p((double)x); }
float sc_math_powf(float x, float y) { return (float)sc_math_pow((double)x, (double)y); }
float sc_math_cbrtf(float x)  { return (float)sc_math_cbrt((double)x); }
float sc_math_hypotf(float x, float y) { return (float)sc_math_hypot((double)x, (double)y); }
