/* Shared plain-C99 helpers for the bundled math core archive.
 *
 * All transcendentals are evaluated in long double and rounded once to the
 * public return type.  This keeps f32 results free of binary64 double
 * rounding, and gives f64 results comfortably beyond binary64 precision.
 * The archive calls no libm functions. */
#ifndef SC_MATH_CORE_PRIV_H
#define SC_MATH_CORE_PRIV_H

#include <stdint.h>
#include <string.h>

static inline uint64_t core_d2u(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof u);
    return u;
}

static inline double core_u2d(uint64_t u) {
    double x;
    memcpy(&x, &u, sizeof x);
    return x;
}

static inline long double core_inf(void) {
    return (long double)core_u2d(UINT64_C(0x7FF0000000000000));
}

static inline long double core_nan(void) {
    return (long double)core_u2d(UINT64_C(0x7FF8000000000000));
}

static inline int core_isnan(long double x) { return x != x; }
static inline int core_isinf(long double x) {
    const long double inf = core_inf();
    return x == inf || x == -inf;
}
static inline int core_isneg(long double x) {
    double d = (double)x;
    return (int)(core_d2u(d) >> 63);
}
static inline long double core_abs(long double x) {
    if (x < 0.0L) return -x;
    if (x == 0.0L) return 0.0L;
    return x;
}
static inline long double core_exp(long double x);
static inline long double core_log(long double x);

static inline long double core_sqrt_pos(long double x) {
    long double g;
    int i;
    if (x <= 0.0L) return 0.0L;
    if (core_isinf(x)) return x;
    g = core_exp(0.5L * core_log(x));
    for (i = 0; i < 2; i++)
        g = 0.5L * (g + x / g);
    return g;
}

#define CORE_LN2 0.693147180559945309417232121458176568L
#define CORE_LN2_HI 0x1.62e42fee00000p-1L
#define CORE_LN2_LO 0x1.a39ef35793c76p-33L
#define CORE_INV_LN2 1.44269504088896340735992468100189214L
#define CORE_LN10 2.30258509299404568401799145468436421L
#define CORE_INV_LN10 0.434294481903251827651128918916605082L
#define CORE_PI 3.14159265358979323846264338327950288L
#define CORE_PI_2 1.57079632679489661923132169163975144L
#define CORE_PI_4 0.785398163397448309615660845819875721L
#define CORE_2PI 6.28318530717958647692528676655900577L

/* Range reduction constants for sin/cos (pi/2 split into disjoint pieces). */
#define CORE_PIO2_1 0x1.921fb54400000p+0L
#define CORE_PIO2_2 0x1.0b4611a600000p-34L
#define CORE_PIO2_2T 0x1.3198a2e037073p-69L

static inline long double core_scale2(long double x, long long k) {
    if (x == 0.0L || core_isnan(x) || core_isinf(x) || k == 0) return x;
    if (k > 20000) return core_isneg(x) ? -core_inf() : core_inf();
    if (k < -20000) return core_isneg(x) ? -0.0L : 0.0L;
    while (k >= 512) { x *= 0x1p512L; k -= 512; if (core_isinf(x)) return x; }
    while (k >= 64)  { x *= 0x1p64L;  k -= 64;  if (core_isinf(x)) return x; }
    while (k >= 8)   { x *= 0x1p8L;   k -= 8;   if (core_isinf(x)) return x; }
    while (k > 0)    { x *= 2.0L;     k--;      if (core_isinf(x)) return x; }
    while (k <= -512) { x *= 0x1p-512L; k += 512; if (x == 0.0L) return x; }
    while (k <= -64)  { x *= 0x1p-64L;  k += 64;  if (x == 0.0L) return x; }
    while (k <= -8)   { x *= 0x1p-8L;   k += 8;   if (x == 0.0L) return x; }
    while (k < 0)     { x *= 0.5L;      k++;      if (x == 0.0L) return x; }
    return x;
}

/* Normalize positive finite x to m in [1, 2) with x == m * 2^e. */
static inline long double core_norm(long double x, long long *e) {
    long long k = 0;
    while (x >= 0x1p64L) { x *= 0x1p-64L; k += 64; }
    while (x < 0x1p-64L) { x *= 0x1p64L; k -= 64; }
    while (x >= 2.0L) { x *= 0.5L; k++; }
    while (x < 1.0L) { x *= 2.0L; k--; }
    *e = k;
    return x;
}

static inline long double core_floor_ld(long double x) {
    long long k;
    if (core_isnan(x) || core_isinf(x)) return x;
    if (core_abs(x) >= 0x1p63L) return x;
    k = (long long)x;
    if ((long double)k > x) k--;
    return (long double)k;
}

static inline int core_is_int(long double x) {
    if (core_isnan(x) || core_isinf(x)) return 0;
    return core_floor_ld(x) == x;
}

static inline int core_is_odd_int(long double x) {
    long long k;
    if (!core_is_int(x)) return 0;
    if (core_abs(x) >= 0x1p53L) return 0; /* all representable integers there are even */
    k = (long long)x;
    return (k & 1) != 0;
}

static inline long double core_exp(long double x) {
    long long k;
    long double r, term, sum;
    int i;
    if (core_isnan(x)) return x;
    if (core_isinf(x)) return x > 0.0L ? core_inf() : 0.0L;
    if (x == 0.0L) return 1.0L;
    if (x > 11356.0L) return core_inf();
    if (x < -11360.0L) return 0.0L;
    k = (long long)(x * CORE_INV_LN2 + (x >= 0.0L ? 0.5L : -0.5L));
    r = ((x - (long double)k * CORE_LN2_HI) -
         (long double)k * CORE_LN2_LO);
    sum = 1.0L;
    term = 1.0L;
    for (i = 1; i <= 28; i++) {
        term *= r / (long double)i;
        sum += term;
        if (core_abs(term) < 1e-24L * core_abs(sum) && i > 8) break;
    }
    return core_scale2(sum, k);
}

static inline long double core_log(long double x) {
    long long e;
    long double m, t, t2, term, sum;
    int i;
    if (core_isnan(x)) return x;
    if (x < 0.0L) return core_nan();
    if (x == 0.0L) return -core_inf();
    if (core_isinf(x)) return core_inf();
    if (x == 1.0L) return 0.0L;
    m = core_norm(x, &e);
    if (m > 1.41421356237309504880168872420969808L) {
        m *= 0.5L;
        e++;
    }
    if (m == 1.0L)
        return (long double)e * CORE_LN2_HI + (long double)e * CORE_LN2_LO;
    t = (m - 1.0L) / (m + 1.0L);
    t2 = t * t;
    term = t;
    sum = t;
    for (i = 1; i <= 48; i++) {
        term *= t2;
        sum += term / (long double)(2 * i + 1);
        if (core_abs(term) < 1e-24L * core_abs(sum) && i > 8) break;
    }
    sum *= 2.0L;
    return (long double)e * CORE_LN2_HI +
           ((long double)e * CORE_LN2_LO + sum);
}

static inline long double core_expm1(long double x) {
    long double term, sum;
    int i;
    if (core_isnan(x)) return x;
    if (x == 0.0L) return x;
    if (x > 11356.0L) return core_inf();
    if (x < -11360.0L) return -1.0L;
    if (core_abs(x) < 0.5L) {
        term = x;
        sum = x;
        for (i = 2; i <= 30; i++) {
            term *= x / (long double)i;
            sum += term;
            if (core_abs(term) < 1e-24L * core_abs(sum) && i > 8) break;
        }
        return sum;
    }
    return core_exp(x) - 1.0L;
}

static inline long double core_log1p(long double x) {
    long double term, sum;
    int i;
    if (core_isnan(x)) return x;
    if (x < -1.0L) return core_nan();
    if (x == -1.0L) return -core_inf();
    if (x == 0.0L) return x;
    if (core_abs(x) < 0.5L) {
        term = x;
        sum = x;
        for (i = 2; i <= 60; i++) {
            term = -term * x;
            sum += term / (long double)i;
            if (core_abs(term) < 1e-24L * core_abs(sum) && i > 10) break;
        }
        return sum;
    }
    return core_log(1.0L + x);
}

static inline long double core_log2(long double x) {
    long long e;
    long double m;
    if (core_isnan(x)) return x;
    if (x < 0.0L) return core_nan();
    if (x == 0.0L) return -core_inf();
    if (core_isinf(x)) return core_inf();
    if (x == 1.0L) return 0.0L;
    m = core_norm(x, &e);
    if (m == 1.0L) return (long double)e;
    return core_log(x) * CORE_INV_LN2;
}

static inline long double core_log10(long double x) {
    if (core_isnan(x) || x < 0.0L) return core_isnan(x) ? x : core_nan();
    if (x == 0.0L) return -core_inf();
    if (core_isinf(x)) return core_inf();
    return core_log(x) * CORE_INV_LN10;
}

static inline long double core_sin_poly(long double r) {
    long double r2 = r * r, term = r, sum = r;
    int n;
    for (n = 1; n <= 12; n++) {
        term *= -r2 / (long double)((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

static inline long double core_cos_poly(long double r) {
    long double r2 = r * r, term = 1.0L, sum = 1.0L;
    int n;
    for (n = 1; n <= 12; n++) {
        term *= -r2 / (long double)((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

/* 1280 bits of 2/pi after the binary point, MSB first per word. */
static inline const uint32_t *core_inv_pi2_words(void) {
    static const uint32_t w[] = { 0xa2f9836eu, 0x4e441529u, 0xfc2757d1u, 0xf534ddc0u, 0xdb629599u, 0x3c439041u, 0xfe5163abu, 0xdebbc561u, 0xb7246e3au, 0x424dd2e0u, 0x06492eeau, 0x09d1921cu, 0xfe1deb1cu, 0xb129a73eu, 0xe88235f5u, 0x2ebb4484u, 0xe99c7026u, 0xb45f7e41u, 0x3991d639u, 0x835339f4u, 0x9c845f8bu, 0xbdf9283bu, 0x1ff897ffu, 0xde05980fu, 0xef2f118bu, 0x5a0a6d1fu, 0x6d367ecfu, 0x27cb09b7u, 0x4f463f66u, 0x9e5fea2du, 0x7527bac7u, 0xebe5f17bu, 0x3d0739f7u, 0x8a5292eau, 0x6bfb5fb1u, 0x1f8d5d08u, 0x56033046u, 0xfc7b6babu, 0xf0cfbc20u, 0x9af4361du };
    return w;
}

static inline int core_inv_pi2_bit(unsigned k) {
    const uint32_t *w = core_inv_pi2_words();
    unsigned idx = k - 1u;
    return (int)((w[idx >> 5] >> (31u - (idx & 31u))) & 1u);
}

/* Payne-Hanek reduction of a binary64 argument: x = n*(pi/2) + r,
 * returns n mod 4 and stores r in [-pi/4, pi/4]. */
static inline int core_reduce_big(double d, long double *r_out) {
    uint64_t u = core_d2u(d);
    int neg = (int)(u >> 63);
    uint64_t ab = u & UINT64_C(0x7fffffffffffffff);
    unsigned ef = (unsigned)(ab >> 52);
    uint64_t m = (ab & UINT64_C(0x000fffffffffffff)) | UINT64_C(0x0010000000000000);
    int e = (int)ef - 1023;
    int j = e - 52;
    int kstart = j - 1;
    int kend = j + 128;
    uint32_t kf[5] = {0, 0, 0, 0, 0};
    uint32_t ml[3] = {(uint32_t)m, (uint32_t)(m >> 32), 0};
    uint32_t prod[5] = {0, 0, 0, 0, 0};
    uint64_t frac;
    long double f;
    int n, k, i, jj;

    if (kstart < 1) kstart = 1;
    for (k = kstart; k <= kend; k++) {
        int pos = j - k + 128;
        if (pos < 0 || pos > 129) continue;
        if (core_inv_pi2_bit((unsigned)k))
            kf[pos >> 5] |= UINT32_C(1) << (pos & 31);
    }
    for (i = 0; i < 2; i++) {
        uint64_t carry = 0;
        for (jj = 0; jj < 5 - i; jj++) {
            uint64_t cur = (uint64_t)prod[i + jj] +
                           (uint64_t)ml[i] * (uint64_t)kf[jj] + carry;
            prod[i + jj] = (uint32_t)cur;
            carry = cur >> 32;
        }
    }
    /* y = |x|*(2/pi) mod 4 times 2^64: bits 64..129 of M*K_F. */
    frac = (uint64_t)prod[2] | ((uint64_t)prod[3] << 32);
    n = (int)(prod[4] & 3u);
    f = (long double)frac * 0x1p-64L;
    if (f >= 0.5L) {
        f -= 1.0L;
        n++;
    }
    n &= 3;
    *r_out = f * CORE_PI_2;
    if (neg) {
        *r_out = -*r_out;
        n = (-n) & 3;
    }
    return n;
}

static inline void core_sincos(long double x, long double *s, long double *c) {
    long double r;
    long long q;
    int qmod;
    if (core_isnan(x) || core_isinf(x)) {
        *s = core_nan();
        *c = core_nan();
        return;
    }
    if (core_abs(x) < 0x1p30L) {
        q = (long long)(x * (2.0L / CORE_PI) + (x >= 0.0L ? 0.5L : -0.5L));
        r = ((x - (long double)q * CORE_PIO2_1) -
             (long double)q * CORE_PIO2_2) -
             (long double)q * CORE_PIO2_2T;
        qmod = (int)(q & 3);
        if (qmod < 0) qmod += 4;
    } else {
        double d = (double)x;
        uint64_t u = core_d2u(d);
        unsigned ef = (unsigned)((u & UINT64_C(0x7fffffffffffffff)) >> 52);
        if (ef == 0x7ffu) {
            *s = core_nan();
            *c = core_nan();
            return;
        }
        qmod = core_reduce_big(d, &r);
    }
    if (qmod == 0) {
        *s = core_sin_poly(r);
        *c = core_cos_poly(r);
    } else if (qmod == 1) {
        *s = core_cos_poly(r);
        *c = -core_sin_poly(r);
    } else if (qmod == 2) {
        *s = -core_sin_poly(r);
        *c = -core_cos_poly(r);
    } else {
        *s = -core_cos_poly(r);
        *c = core_sin_poly(r);
    }
}

static inline long double core_sin(long double x) {
    long double s, c;
    if (core_isnan(x) || core_isinf(x)) return core_nan();
    if (x == 0.0L) return x;
    core_sincos(x, &s, &c);
    return s;
}

static inline long double core_cos(long double x) {
    long double s, c;
    if (core_isnan(x) || core_isinf(x)) return core_nan();
    if (x == 0.0L) return 1.0L;
    core_sincos(x, &s, &c);
    return c;
}

static inline long double core_tan(long double x) {
    long double s, c;
    if (core_isnan(x) || core_isinf(x)) return core_nan();
    if (x == 0.0L) return x;
    core_sincos(x, &s, &c);
    if (c == 0.0L) return core_isneg(s) ? -core_inf() : core_inf();
    return s / c;
}

static inline long double core_atan_small(long double x) {
    long double x2 = x * x, term = x, sum = x;
    int k;
    for (k = 1; k <= 80; k++) {
        term *= -x2;
        sum += term / (long double)(2 * k + 1);
        if (core_abs(term) < 1e-25L * core_abs(sum) && k > 8) break;
    }
    return sum;
}

static inline long double core_atan_pos(long double x) {
    if (x > 0.41421356237309504880168872420969808L) {
        long double t = (x - 1.0L) / (x + 1.0L);
        return CORE_PI_4 + core_atan_small(t);
    }
    return core_atan_small(x);
}

static inline long double core_atan(long double x) {
    int neg;
    long double ax, r;
    if (core_isnan(x)) return x;
    if (x == 0.0L) return x;
    if (core_isinf(x)) return x > 0.0L ? CORE_PI_2 : -CORE_PI_2;
    neg = x < 0.0L;
    ax = neg ? -x : x;
    if (ax > 1.0L)
        r = CORE_PI_2 - core_atan_pos(1.0L / ax);
    else
        r = core_atan_pos(ax);
    return neg ? -r : r;
}

static inline long double core_atan2(long double y, long double x) {
    int ys = core_isneg(y), xs = core_isneg(x);
    if (core_isnan(x) || core_isnan(y)) return core_nan();
    if (y == 0.0L) {
        if (xs) return ys ? -CORE_PI : CORE_PI;
        return ys ? -0.0L : 0.0L;
    }
    if (x == 0.0L) return y > 0.0L ? CORE_PI_2 : -CORE_PI_2;
    if (core_isinf(x)) {
        if (core_isinf(y)) {
            if (x > 0.0L) return y > 0.0L ? CORE_PI_4 : -CORE_PI_4;
            return y > 0.0L ? 3.0L * CORE_PI_4 : -3.0L * CORE_PI_4;
        }
        if (x > 0.0L) return y > 0.0L ? 0.0L : -0.0L;
        return y > 0.0L ? CORE_PI : -CORE_PI;
    }
    if (core_isinf(y)) return y > 0.0L ? CORE_PI_2 : -CORE_PI_2;
    if (x > 0.0L) return core_atan(y / x);
    return y > 0.0L ? core_atan(y / x) + CORE_PI
                    : core_atan(y / x) - CORE_PI;
}

static inline long double core_asin(long double x) {
    long double ax, r;
    if (core_isnan(x) || core_abs(x) > 1.0L) return core_nan();
    if (x == 0.0L) return x;
    if (x == 1.0L) return CORE_PI_2;
    if (x == -1.0L) return -CORE_PI_2;
    ax = core_abs(x);
    r = core_atan2(x, core_sqrt_pos((1.0L - ax) * (1.0L + ax)));
    return r;
}

static inline long double core_acos(long double x) {
    long double ax;
    if (core_isnan(x) || core_abs(x) > 1.0L) return core_nan();
    if (x == 1.0L) return 0.0L;
    if (x == -1.0L) return CORE_PI;
    ax = core_abs(x);
    return core_atan2(core_sqrt_pos((1.0L - ax) * (1.0L + ax)), x);
}

static inline long double core_sinh(long double x) {
    long double ax, e, term, sum;
    int i;
    if (core_isnan(x) || core_isinf(x) || x == 0.0L) return x;
    ax = core_abs(x);
    if (ax < 0.5L) {
        term = x;
        sum = x;
        for (i = 2; i <= 24; i++) {
            term *= (x * x) / (long double)((2 * i - 2) * (2 * i - 1));
            sum += term;
            if (core_abs(term) < 1e-24L * core_abs(sum) && i > 6) break;
        }
        return sum;
    }
    e = core_exp(ax);
    e = 0.5L * (e - 1.0L / e);
    return x < 0.0L ? -e : e;
}

static inline long double core_cosh(long double x) {
    long double ax, e, term, sum;
    int i;
    if (core_isnan(x)) return x;
    if (core_isinf(x)) return core_inf();
    ax = core_abs(x);
    if (ax < 0.5L) {
        term = 1.0L;
        sum = 1.0L;
        for (i = 1; i <= 24; i++) {
            term *= (x * x) / (long double)((2 * i - 1) * (2 * i));
            sum += term;
            if (core_abs(term) < 1e-24L * core_abs(sum) && i > 6) break;
        }
        return sum;
    }
    e = core_exp(ax);
    return 0.5L * (e + 1.0L / e);
}

static inline long double core_tanh(long double x) {
    long double ax, e, r;
    if (core_isnan(x)) return x;
    if (core_isinf(x)) return x > 0.0L ? 1.0L : -1.0L;
    if (x == 0.0L) return x;
    ax = core_abs(x);
    if (ax < 0.5L) {
        /* tanh x = x - x^3/3 + 2x^5/15 ... via expm1 identity for stability */
        r = core_expm1(2.0L * x);
        return r / (r + 2.0L);
    }
    if (ax > 40.0L) return x > 0.0L ? 1.0L : -1.0L;
    e = core_exp(2.0L * ax);
    r = (e - 1.0L) / (e + 1.0L);
    return x < 0.0L ? -r : r;
}

static inline long double core_asinh(long double x) {
    long double ax, s;
    if (core_isnan(x) || core_isinf(x) || x == 0.0L) return x;
    ax = core_abs(x);
    s = core_sqrt_pos(1.0L + ax * ax);
    return x < 0.0L ? -core_log1p(ax + (ax * ax) / (1.0L + s))
                    :  core_log1p(ax + (ax * ax) / (1.0L + s));
}

static inline long double core_acosh(long double x) {
    long double u;
    if (core_isnan(x) || x < 1.0L) return core_nan();
    if (core_isinf(x)) return core_inf();
    if (x == 1.0L) return 0.0L;
    if (x < 2.0L) {
        u = x - 1.0L;
        return core_log1p(u + core_sqrt_pos(u * (x + 1.0L)));
    }
    return core_log(x + core_sqrt_pos(x * x - 1.0L));
}

static inline long double core_atanh(long double x) {
    long double ax, term, sum;
    int i;
    if (core_isnan(x) || core_abs(x) > 1.0L) return core_nan();
    if (x == 1.0L) return core_inf();
    if (x == -1.0L) return -core_inf();
    if (x == 0.0L) return x;
    ax = core_abs(x);
    if (ax < 0.5L) {
        term = x;
        sum = x;
        for (i = 2; i <= 80; i++) {
            term *= x * x;
            sum += term / (long double)(2 * i - 1);
            if (core_abs(term) < 1e-24L * core_abs(sum) && i > 8) break;
        }
        return sum;
    }
    return 0.5L * core_log((1.0L + x) / (1.0L - x));
}

static inline long double core_pow(long double x, long double y) {
    int xneg, yinf, xinf;
    long double ax, r;
    if (y == 0.0L) return 1.0L;
    if (x == 1.0L) return 1.0L;
    if (core_isnan(x) || core_isnan(y)) return core_nan();
    xneg = core_isneg(x);
    ax = core_abs(x);
    xinf = core_isinf(x);
    yinf = core_isinf(y);
    if (x == 0.0L) {
        int odd = core_is_odd_int(y);
        int neg = xneg && odd;
        if (y > 0.0L) return neg ? -0.0L : 0.0L;
        return neg ? -core_inf() : core_inf();
    }
    if (xinf) {
        int odd = core_is_odd_int(y);
        int neg = xneg && odd;
        if (y > 0.0L) return neg ? -core_inf() : core_inf();
        return neg ? -0.0L : 0.0L;
    }
    if (yinf) {
        if (ax == 1.0L) return 1.0L;
        if ((ax > 1.0L) == (y > 0.0L)) return core_inf();
        return 0.0L;
    }
    if (xneg) {
        if (!core_is_int(y)) return core_nan();
        r = core_exp(y * core_log(ax));
        return core_is_odd_int(y) ? -r : r;
    }
    return core_exp(y * core_log(x));
}

static inline long double core_cbrt(long double x) {
    int neg;
    long double ax, g;
    int i;
    if (core_isnan(x) || core_isinf(x) || x == 0.0L) return x;
    neg = x < 0.0L;
    ax = neg ? -x : x;
    g = core_exp(core_log(ax) / 3.0L);
    for (i = 0; i < 5; i++)
        g = (2.0L * g + ax / (g * g)) / 3.0L;
    return neg ? -g : g;
}

static inline long double core_hypot(long double x, long double y) {
    long double ax, ay, t, r;
    if (core_isinf(x) || core_isinf(y)) return core_inf();
    if (core_isnan(x) || core_isnan(y)) return core_nan();
    ax = core_abs(x);
    ay = core_abs(y);
    if (ax < ay) { t = ax; ax = ay; ay = t; }
    if (ax == 0.0L) return 0.0L;
    r = ay / ax;
    return ax * core_sqrt_pos(1.0L + r * r);
}

#endif
