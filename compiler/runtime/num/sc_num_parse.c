#include "craft_num.h"

#include <string.h>

/* Exact fixed-capacity unsigned big integer, base 2^32, little endian.
 * 256 limbs = 8192 bits covers 800 decimal digits scaled by 5^1123 and the
 * binary shifts to the target's normal/subnormal rounding position. */
#define NP_LIMBS 256
typedef struct NBig {
    uint32_t d[NP_LIMBS];
    int n;
} NBig;

static void nb_zero(NBig *a) { a->n = 0; }

static void nb_trim(NBig *a) {
    while (a->n > 0 && a->d[a->n - 1] == 0)
        a->n--;
}

static void nb_from_u64(NBig *a, uint64_t v) {
    a->n = 0;
    if (v == 0)
        return;
    a->d[a->n++] = (uint32_t)(v & 0xffffffffu);
    if (v >> 32)
        a->d[a->n++] = (uint32_t)(v >> 32);
}

static int nb_is_zero(const NBig *a) { return a->n == 0; }

static int nb_bitlen(const NBig *a) {
    uint32_t top;
    int b = 0;

    if (a->n == 0)
        return 0;
    top = a->d[a->n - 1];
    while (top) {
        b++;
        top >>= 1;
    }
    return (a->n - 1) * 32 + b;
}

static void nb_mul_small(NBig *a, uint32_t m) {
    uint64_t carry = 0;
    int i;

    if (m == 0 || a->n == 0) {
        a->n = 0;
        return;
    }
    for (i = 0; i < a->n; i++) {
        uint64_t cur = (uint64_t)a->d[i] * (uint64_t)m + carry;
        a->d[i] = (uint32_t)cur;
        carry = cur >> 32;
    }
    while (carry && a->n < NP_LIMBS) {
        a->d[a->n++] = (uint32_t)carry;
        carry >>= 32;
    }
    nb_trim(a);
}

static void nb_add_small(NBig *a, uint32_t v) {
    uint64_t carry = v;
    int i = 0;

    while (carry) {
        uint64_t cur;
        if (i >= a->n) {
            if (i >= NP_LIMBS)
                return;
            a->d[i] = 0;
            a->n = i + 1;
        }
        cur = (uint64_t)a->d[i] + carry;
        a->d[i] = (uint32_t)cur;
        carry = cur >> 32;
        i++;
    }
}

/* a <<= bits; returns 0 if the fixed work area would overflow. */
static int nb_shl(NBig *a, int bits) {
    int ws, bs, oldn, newn, i;

    if (bits <= 0 || a->n == 0)
        return 1;
    ws = bits / 32;
    bs = bits % 32;
    oldn = a->n;
    newn = oldn + ws + (bs ? 1 : 0);
    if (newn > NP_LIMBS)
        return 0;
    for (i = newn - 1; i >= 0; i--) {
        uint32_t v = 0;
        int src = i - ws;

        if (bs == 0) {
            if (src >= 0 && src < oldn)
                v = a->d[src];
        } else {
            if (src >= 0 && src < oldn)
                v = a->d[src] << bs;
            if (src - 1 >= 0 && src - 1 < oldn)
                v |= a->d[src - 1] >> (32 - bs);
        }
        a->d[i] = v;
    }
    a->n = newn;
    nb_trim(a);
    return 1;
}

static int nb_cmp(const NBig *a, const NBig *b) {
    int i;

    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i])
            return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

/* a -= b, assuming a >= b. */
static void nb_sub(NBig *a, const NBig *b) {
    uint64_t borrow = 0;
    int i;

    for (i = 0; i < a->n; i++) {
        uint64_t bv = (uint64_t)(i < b->n ? b->d[i] : 0) + borrow;
        uint64_t av = a->d[i];

        if (av < bv) {
            a->d[i] = (uint32_t)(av + ((uint64_t)1 << 32) - bv);
            borrow = 1;
        } else {
            a->d[i] = (uint32_t)(av - bv);
            borrow = 0;
        }
    }
    nb_trim(a);
}

/* Multiply a by 5^k.  Chunks of 13 keep the small multiplier under 2^31. */
static void nb_mul_pow5(NBig *a, int k) {
    static const uint32_t p5[13] = {
        1u, 5u, 25u, 125u, 625u, 3125u, 15625u, 78125u,
        390625u, 1953125u, 9765625u, 48828125u, 244140625u
    };

    while (k >= 13) {
        nb_mul_small(a, 1220703125u);
        k -= 13;
    }
    if (k > 0)
        nb_mul_small(a, p5[k]);
}

/* floor(log2(a / b)) for positive a and b. */
static int nb_ratio_log2(const NBig *a, const NBig *b) {
    int d = nb_bitlen(a) - nb_bitlen(b);
    int c;

    if (d >= 0) {
        NBig t = *b;
        (void)nb_shl(&t, d);
        c = nb_cmp(a, &t);
        return c >= 0 ? d : d - 1;
    } else {
        NBig t = *a;
        (void)nb_shl(&t, -d);
        c = nb_cmp(&t, b);
        return c >= 0 ? d : d - 1;
    }
}

/* Round a / b to nearest integer, ties to even; sticky marks a positive
 * infinitesimal below the retained decimal precision that only breaks an
 * exact half-way tie upward. */
static uint64_t nb_div_round(const NBig *a, const NBig *b, int sticky) {
    NBig r = *a;
    uint64_t q = 0;
    int high = nb_bitlen(a) - nb_bitlen(b);
    int i;

    if (high >= 0) {
        if (high > 63)
            high = 63;
        for (i = high; i >= 0; i--) {
            NBig t = *b;
            if (!nb_shl(&t, i))
                continue;
            if (nb_cmp(&r, &t) >= 0) {
                nb_sub(&r, &t);
                q |= (uint64_t)1 << i;
            }
        }
    }
    if (!nb_is_zero(&r)) {
        NBig twice = r;
        int c;
        (void)nb_shl(&twice, 1);
        c = nb_cmp(&twice, b);
        if (c > 0 || (c == 0 && (sticky || (q & 1u))))
            q++;
    }
    return q;
}

static int ascii_lower(uint8_t c) {
    if (c >= 'A' && c <= 'Z')
        return (int)(c + 32);
    return (int)c;
}

static int word_prefix_ci(const uint8_t *p, size_t n, const char *w) {
    size_t i = 0;

    while (w[i] != '\0') {
        if (i >= n || ascii_lower(p[i]) != (int)(unsigned char)w[i])
            return 0;
        i++;
    }
    return 1;
}

static uint64_t sign_bits(int neg, int is_f32) {
    if (!neg)
        return 0;
    return is_f32 ? (UINT64_C(1) << 31) : (UINT64_C(1) << 63);
}

static uint64_t inf_bits(int neg, int is_f32) {
    uint64_t s = sign_bits(neg, is_f32);
    if (is_f32)
        return s | (((UINT64_C(1) << 8) - 1) << 23);
    return s | (((UINT64_C(1) << 11) - 1) << 52);
}

static uint64_t nan_bits(int neg, int is_f32) {
    if (is_f32)
        return sign_bits(neg, 1) | (((UINT64_C(1) << 8) - 1) << 23) |
               (UINT64_C(1) << 22);
    return sign_bits(neg, 0) | (((UINT64_C(1) << 11) - 1) << 52) |
           (UINT64_C(1) << 51);
}

static uint64_t signed_zero_bits(int neg, int is_f32) {
    return sign_bits(neg, is_f32);
}

#define NP_MAX_SIG 800

static long long sat_add_ll(long long a, long long b) {
    const long long lim = 1000000000000000LL;
    if (b > 0 && a > lim - b)
        return lim;
    if (b < 0 && a < -lim - b)
        return -lim;
    return a + b;
}

static long long sat_sub_ll(long long a, long long b) {
    return sat_add_ll(a, -b);
}

static int parse_decimal_bits(const uint8_t *p, size_t n, int is_f32,
                              uint64_t *out_bits) {
    size_t i = 0;
    int neg = 0;
    int seen_dot = 0;
    int any_digit = 0;
    int started = 0;
    int sticky = 0;
    long long frac_count = 0;
    long long sig_count = 0;
    long long exp_val = 0;
    int eneg = 0;
    long long exp10;
    long long kept;
    long long msd;
    int pbits, bias, emax, emin, qexp, max_msd, min_msd;
    NBig D, N, Q;
    int p2;
    int E, shift;
    uint64_t q, bits;

    if (n > 0 && (p[0] == '+' || p[0] == '-')) {
        neg = p[0] == '-';
        i = 1;
    }
    if (i == n)
        return 0; /* caller maps with *kind = Empty, *at = n */

    nb_zero(&D);
    while (i < n) {
        uint8_t c = p[i];
        if (c == '.' && !seen_dot) {
            seen_dot = 1;
            i++;
            continue;
        }
        if (c >= '0' && c <= '9') {
            any_digit = 1;
            if (seen_dot) {
                if (frac_count < 1000000000000000LL)
                    frac_count++;
            }
            if (!started && c == '0') {
                i++;
                continue;
            }
            if (!started)
                started = 1;
            if (sig_count < NP_MAX_SIG) {
                nb_mul_small(&D, 10u);
                nb_add_small(&D, (uint32_t)(c - '0'));
            } else if (c != '0') {
                sticky = 1;
            }
            if (sig_count < 1000000000000000LL)
                sig_count++;
            i++;
            continue;
        }
        break;
    }
    if (!any_digit)
        return 0; /* caller maps with *kind = InvalidDigit, *at = i */

    if (i < n && (p[i] == 'e' || p[i] == 'E')) {
        size_t ed;
        i++;
        if (i < n && (p[i] == '+' || p[i] == '-')) {
            eneg = p[i] == '-';
            i++;
        }
        ed = i;
        while (i < n && p[i] >= '0' && p[i] <= '9') {
            if (exp_val < 1000000000000000LL)
                exp_val = exp_val * 10 + (long long)(p[i] - '0');
            i++;
        }
        if (i == ed)
            return 0; /* InvalidDigit at i (missing exponent digits) */
        if (eneg)
            exp_val = -exp_val;
    }
    if (i != n)
        return 0; /* InvalidDigit at first trailing byte */

    if (nb_is_zero(&D)) {
        *out_bits = signed_zero_bits(neg, is_f32);
        return 1;
    }

    kept = sig_count < NP_MAX_SIG ? sig_count : NP_MAX_SIG;
    exp10 = sat_add_ll(sat_sub_ll(exp_val, frac_count),
                       sat_sub_ll(sig_count, kept));
    msd = sat_add_ll(exp10, kept - 1);

    pbits = is_f32 ? 24 : 53;
    bias = is_f32 ? 127 : 1023;
    emax = is_f32 ? 127 : 1023;
    emin = is_f32 ? -126 : -1022;
    qexp = emin - (pbits - 1);
    max_msd = is_f32 ? 38 : 308;
    min_msd = is_f32 ? -46 : -324;

    if (msd > max_msd) {
        *out_bits = inf_bits(neg, is_f32);
        return 1;
    }
    if (msd < min_msd) {
        *out_bits = signed_zero_bits(neg, is_f32);
        return 1;
    }

    if (exp10 > 1000000000LL || exp10 < -1000000000LL) {
        *out_bits = msd >= 0 ? inf_bits(neg, is_f32)
                             : signed_zero_bits(neg, is_f32);
        return 1;
    }
    p2 = (int)exp10;
    N = D;
    nb_from_u64(&Q, 1);
    if (p2 >= 0)
        nb_mul_pow5(&N, p2);
    else
        nb_mul_pow5(&Q, -p2);

    E = nb_ratio_log2(&N, &Q) + p2;
    if (E > emax) {
        *out_bits = inf_bits(neg, is_f32);
        return 1;
    }
    if (E >= emin) {
        shift = p2 + (pbits - 1) - E;
        if (shift >= 0) {
            if (!nb_shl(&N, shift)) {
                *out_bits = inf_bits(neg, is_f32);
                return 1;
            }
        } else if (!nb_shl(&Q, -shift)) {
            *out_bits = inf_bits(neg, is_f32);
            return 1;
        }
        q = nb_div_round(&N, &Q, sticky);
        if (q >= (UINT64_C(1) << pbits)) {
            q >>= 1;
            E++;
            if (E > emax) {
                *out_bits = inf_bits(neg, is_f32);
                return 1;
            }
        }
        bits = sign_bits(neg, is_f32) |
               ((uint64_t)(E + bias) << (pbits - 1)) |
               (q - (UINT64_C(1) << (pbits - 1)));
        *out_bits = bits;
        return 1;
    } else {
        shift = p2 - qexp;
        if (shift >= 0) {
            if (!nb_shl(&N, shift)) {
                *out_bits = inf_bits(neg, is_f32);
                return 1;
            }
        } else if (!nb_shl(&Q, -shift)) {
            *out_bits = inf_bits(neg, is_f32);
            return 1;
        }
        q = nb_div_round(&N, &Q, sticky);
        if (q == 0) {
            *out_bits = signed_zero_bits(neg, is_f32);
        } else if (q >= (UINT64_C(1) << (pbits - 1))) {
            bits = sign_bits(neg, is_f32) |
                   (UINT64_C(1) << (pbits - 1)) |
                   (q - (UINT64_C(1) << (pbits - 1)));
            *out_bits = bits;
        } else {
            *out_bits = sign_bits(neg, is_f32) | q;
        }
        return 1;
    }
}

static int num_parse_bits(const uint8_t *p, size_t n, int is_f32,
                          uint64_t *out_bits, int *kind, size_t *at) {
    size_t i = 0;
    int neg = 0;
    int special = 0;

    if (n == 0) {
        *kind = 0;
        *at = 0;
        return 0;
    }
    if (p[0] == '+' || p[0] == '-') {
        neg = p[0] == '-';
        i = 1;
    }
    if (i == n) {
        *kind = 0;
        *at = n;
        return 0;
    }
    if (word_prefix_ci(p + i, n - i, "infinity"))
        special = 8;
    else if (word_prefix_ci(p + i, n - i, "inf"))
        special = 3;
    else if (word_prefix_ci(p + i, n - i, "nan"))
        special = 4;
    if (special) {
        size_t wlen = special == 8 ? 8u : 3u;
        if (i + wlen != n) {
            *kind = 1;
            *at = i + wlen;
            return 0;
        }
        if (special == 4)
            *out_bits = nan_bits(neg, is_f32);
        else
            *out_bits = inf_bits(neg, is_f32);
        return 1;
    }
    if (parse_decimal_bits(p, n, is_f32, out_bits))
        return 1;
    /* Re-scan to classify and locate the decimal failure. */
    {
        size_t j = (p[0] == '+' || p[0] == '-') ? 1 : 0;
        int dot = 0;
        int any = 0;
        while (j < n) {
            uint8_t c = p[j];
            if (c == '.' && !dot) { dot = 1; j++; continue; }
            if (c >= '0' && c <= '9') { any = 1; j++; continue; }
            break;
        }
        if (!any) {
            *kind = 1;
            *at = j;
            return 0;
        }
        if (j < n && (p[j] == 'e' || p[j] == 'E')) {
            j++;
            if (j < n && (p[j] == '+' || p[j] == '-')) j++;
            while (j < n && p[j] >= '0' && p[j] <= '9') j++;
        }
        *kind = 1;
        *at = j;
        return 0;
    }
}

int sc_num_parse_f64(const uint8_t *p, size_t n, double *out,
                     int *kind, size_t *at) {
    uint64_t bits = 0;
    double d;

    if (!num_parse_bits(p, n, 0, &bits, kind, at))
        return 0;
    memcpy(&d, &bits, sizeof d);
    *out = d;
    return 1;
}

int sc_num_parse_f32(const uint8_t *p, size_t n, float *out,
                     int *kind, size_t *at) {
    uint64_t bits = 0;
    uint32_t b32;
    float f;

    if (!num_parse_bits(p, n, 1, &bits, kind, at))
        return 0;
    b32 = (uint32_t)bits;
    memcpy(&f, &b32, sizeof f);
    *out = f;
    return 1;
}
