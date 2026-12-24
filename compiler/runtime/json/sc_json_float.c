#include "json_float.h"

#include <stdint.h>
#include <string.h>

/* Fixed-capacity unsigned big integer, base 2^32, little endian.  The sizing
 * covers a 1200-digit decimal significand scaled by 5^k plus binary shifts. */
#define JB_LIMBS 1024
typedef struct JBig {
    uint32_t d[JB_LIMBS];
    int n;
} JBig;

static void jb_zero(JBig *a) { a->n = 0; }

static void jb_trim(JBig *a) {
    while (a->n > 0 && a->d[a->n - 1] == 0)
        a->n--;
}

static void jb_from_u64(JBig *a, uint64_t v) {
    a->n = 0;
    if (v == 0)
        return;
    a->d[a->n++] = (uint32_t)(v & 0xFFFFFFFFu);
    if (v >> 32)
        a->d[a->n++] = (uint32_t)(v >> 32);
}

static int jb_is_zero(const JBig *a) { return a->n == 0; }

static int jb_bitlen(const JBig *a) {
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

static void jb_mul_small(JBig *a, uint32_t m) {
    uint64_t carry = 0;
    int i;

    for (i = 0; i < a->n; i++) {
        uint64_t cur = (uint64_t)a->d[i] * m + carry;
        a->d[i] = (uint32_t)cur;
        carry = cur >> 32;
    }
    while (carry && a->n < JB_LIMBS) {
        a->d[a->n++] = (uint32_t)carry;
        carry >>= 32;
    }
    jb_trim(a);
}

static void jb_add_small(JBig *a, uint32_t v) {
    uint64_t carry = v;
    int i = 0;

    while (carry) {
        uint64_t cur;
        if (i >= a->n) {
            if (i >= JB_LIMBS)
                return;
            a->n = i + 1;
            a->d[i] = 0;
        }
        cur = (uint64_t)a->d[i] + carry;
        a->d[i] = (uint32_t)cur;
        carry = cur >> 32;
        i++;
    }
    jb_trim(a);
}

static void jb_shl(JBig *a, int bits) {
    int ws, bs, oldn, newn, i;

    if (bits <= 0 || a->n == 0)
        return;
    ws = bits / 32;
    bs = bits % 32;
    oldn = a->n;
    newn = oldn + ws + (bs ? 1 : 0);
    if (newn > JB_LIMBS)
        newn = JB_LIMBS;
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
    jb_trim(a);
}

static int jb_cmp(const JBig *a, const JBig *b) {
    int i;

    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i])
            return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

/* a -= b, assuming a >= b */
static void jb_sub(JBig *a, const JBig *b) {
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
    jb_trim(a);
}

static int jb_bit(const JBig *a, int pos) {
    int w;
    if (pos < 0 || pos >= a->n * 32)
        return 0;
    w = pos / 32;
    return (int)((a->d[w] >> (pos % 32)) & 1u);
}

static int jb_any_below(const JBig *a, int bits) {
    int full, rem, i;

    if (bits <= 0)
        return 0;
    if (bits > a->n * 32)
        bits = a->n * 32;
    full = bits / 32;
    rem = bits % 32;
    for (i = 0; i < full; i++)
        if (a->d[i] != 0)
            return 1;
    if (rem && full < a->n)
        if ((a->d[full] & (((uint32_t)1 << rem) - 1u)) != 0)
            return 1;
    return 0;
}

static uint64_t jb_extract64(const JBig *a, int shift) {
    uint64_t q = 0;
    int i;

    for (i = 0; i < 64; i++)
        if (jb_bit(a, shift + i))
            q |= (uint64_t)1 << i;
    return q;
}

static uint64_t jb_low_u64(const JBig *a) {
    uint64_t v = 0;
    if (a->n > 1)
        v |= (uint64_t)a->d[1] << 32;
    if (a->n > 0)
        v |= a->d[0];
    return v;
}

/* Round A / 2^shift to nearest even; A has at most 53 significant bits above
 * the shift for the callers here. */
static uint64_t jb_div2_round_u64(const JBig *a, int shift) {
    uint64_t q;

    if (shift <= 0) {
        JBig t = *a;
        jb_shl(&t, -shift);
        q = (uint64_t)t.d[0];
        if (t.n > 1)
            q |= (uint64_t)t.d[1] << 32;
        return q;
    }
    q = jb_extract64(a, shift);
    if (jb_bit(a, shift - 1) &&
        (jb_any_below(a, shift - 1) || (q & 1u)))
        q++;
    return q;
}

/* Quotient and remainder of A / B, no rounding; quotient must fit in u64. */
static void jb_divmod_u64(const JBig *a, const JBig *b, uint64_t *q_out,
                          int *rem_nz) {
    JBig r = *a;
    uint64_t q = 0;
    int high = jb_bitlen(a) - jb_bitlen(b);
    int i;

    if (high < 0) {
        *q_out = 0;
        *rem_nz = !jb_is_zero(&r);
        return;
    }
    if (high > 63)
        high = 63;
    for (i = high; i >= 0; i--) {
        JBig t = *b;
        jb_shl(&t, i);
        if (jb_cmp(&r, &t) >= 0) {
            jb_sub(&r, &t);
            q |= (uint64_t)1 << i;
        }
    }
    *q_out = q;
    *rem_nz = !jb_is_zero(&r);
}

/* Quotient rounded to nearest even (ties to even), quotient must fit in u64. */
static uint64_t jb_div_round_u64(const JBig *a, const JBig *b) {
    JBig r = *a;
    uint64_t q = 0;
    int high = jb_bitlen(a) - jb_bitlen(b);
    int i;

    if (high >= 0) {
        if (high > 63)
            high = 63;
        for (i = high; i >= 0; i--) {
            JBig t = *b;
            jb_shl(&t, i);
            if (jb_cmp(&r, &t) >= 0) {
                jb_sub(&r, &t);
                q |= (uint64_t)1 << i;
            }
        }
    }
    if (!jb_is_zero(&r)) {
        JBig t = r;
        int c;
        jb_shl(&t, 1);
        c = jb_cmp(&t, b);
        if (c > 0 || (c == 0 && (q & 1u)))
            q++;
    }
    return q;
}

/* Compare A with B * 2^shift. */
static int jb_cmp_shifted(const JBig *a, const JBig *b, long shift) {
    if (shift >= 0) {
        JBig t = *b;
        if (shift >= (long)JB_LIMBS * 32)
            return -1;
        jb_shl(&t, (int)shift);
        return jb_cmp(a, &t);
    } else {
        JBig t = *a;
        long sh = -shift;
        if (sh >= (long)JB_LIMBS * 32)
            return 1;
        jb_shl(&t, (int)sh);
        return jb_cmp(&t, b);
    }
}

static uint64_t pow5_u64_mul(JBig *a, int k) {
    int i;
    for (i = 0; i < k; i++)
        jb_mul_small(a, 5);
    return 0;
}

static double bits_to_double(uint64_t bits) {
    double d;
    memcpy(&d, &bits, sizeof d);
    return d;
}

static uint64_t double_to_bits(double d) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof bits);
    return bits;
}

int scj_parse_f64(const char *s, size_t len, double *out) {
    size_t i = 0;
    int neg = 0, in_frac = 0, started = 0;
    long frac_count = 0, total_sig = 0, kept = 0, dropped = 0, expv = 0;
    long exp10, msd;
    JBig D;

    jb_zero(&D);
    if (len > 0 && s[i] == '-') {
        neg = 1;
        i++;
    }
    while (i < len && s[i] != 'e' && s[i] != 'E') {
        unsigned char c = (unsigned char)s[i];
        if (c == '.') {
            in_frac = 1;
            i++;
            continue;
        }
        if (c >= '0' && c <= '9') {
            if (!started && c == '0') {
                if (in_frac)
                    frac_count++;
                i++;
                continue;
            }
            started = 1;
            total_sig++;
            if (in_frac)
                frac_count++;
            if (kept < 1200) {
                jb_mul_small(&D, 10);
                jb_add_small(&D, (uint32_t)(c - '0'));
                kept++;
            } else {
                dropped++;
            }
            i++;
        } else {
            break;
        }
    }
    if (i < len && (s[i] == 'e' || s[i] == 'E')) {
        int eneg = 0;
        i++;
        if (i < len && (s[i] == '-' || s[i] == '+')) {
            eneg = s[i] == '-';
            i++;
        }
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            if (expv < 1000000)
                expv = expv * 10 + (s[i] - '0');
            i++;
        }
        if (eneg)
            expv = -expv;
    }
    if (jb_is_zero(&D)) {
        uint64_t bits = neg ? (UINT64_C(1) << 63) : 0;
        *out = bits_to_double(bits);
        return 1;
    }
    exp10 = expv - frac_count + dropped;
    msd = total_sig - 1 + expv - frac_count;
    if (msd > 309)
        return 0;
    if (msd < -324) {
        uint64_t bits = neg ? (UINT64_C(1) << 63) : 0;
        *out = bits_to_double(bits);
        return 1;
    }
    if (exp10 >= 0) {
        JBig N = D;
        int b, shift;
        long E;
        uint64_t m, bits;

        pow5_u64_mul(&N, (int)exp10);
        b = jb_bitlen(&N);
        E = (long)b - 1 + exp10;
        if (E > 1023)
            return 0;
        if (E >= -1022) {
            shift = b - 53;
            m = jb_div2_round_u64(&N, shift);
            if (m == (UINT64_C(1) << 53)) {
                m >>= 1;
                E++;
                if (E > 1023)
                    return 0;
            }
            bits = (neg ? (UINT64_C(1) << 63) : 0) |
                   ((uint64_t)(E + 1023) << 52) | (m - (UINT64_C(1) << 52));
            *out = bits_to_double(bits);
            return 1;
        } else {
            long k = exp10 + 1074;
            if (k >= 0) {
                JBig T = N;
                if (k >= (long)JB_LIMBS * 32)
                    return 0;
                jb_shl(&T, (int)k);
                m = jb_low_u64(&T);
            } else {
                int sh = (int)(-k);
                if (sh > jb_bitlen(&N) + 1)
                    m = 0;
                else
                    m = jb_div2_round_u64(&N, sh);
            }
            if (m >= (UINT64_C(1) << 52))
                bits = (neg ? (UINT64_C(1) << 63) : 0) | (UINT64_C(1) << 52);
            else
                bits = (neg ? (UINT64_C(1) << 63) : 0) | m;
            *out = bits_to_double(bits);
            return 1;
        }
    } else {
        int k = (int)(-exp10);
        JBig Q;
        long d, E;

        jb_from_u64(&Q, 1);
        pow5_u64_mul(&Q, k);
        d = (long)jb_bitlen(&D) - (long)jb_bitlen(&Q) - k;
        E = d;
        while (jb_cmp_shifted(&D, &Q, E + k) < 0)
            E--;
        while (jb_cmp_shifted(&D, &Q, E + 1 + k) >= 0)
            E++;
        if (E > 1023)
            return 0;
        if (E >= -1022) {
            long shift = E - 52 + k;
            JBig A = D, B = Q;
            uint64_t m, bits;

            if (shift >= 0) {
                if (shift >= (long)JB_LIMBS * 32)
                    return 0;
                jb_shl(&B, (int)shift);
            } else {
                if (-shift >= (long)JB_LIMBS * 32)
                    return 0;
                jb_shl(&A, (int)(-shift));
            }
            m = jb_div_round_u64(&A, &B);
            if (m == (UINT64_C(1) << 53)) {
                m >>= 1;
                E++;
                if (E > 1023)
                    return 0;
            }
            bits = (neg ? (UINT64_C(1) << 63) : 0) |
                   ((uint64_t)(E + 1023) << 52) | (m - (UINT64_C(1) << 52));
            *out = bits_to_double(bits);
            return 1;
        } else {
            long shift = 1074L - k;
            JBig A = D, B = Q;
            uint64_t m, bits;

            if (shift >= 0) {
                if (shift >= (long)JB_LIMBS * 32)
                    m = 0;
                else {
                    jb_shl(&A, (int)shift);
                    m = jb_div_round_u64(&A, &B);
                }
            } else {
                if (-shift >= (long)JB_LIMBS * 32)
                    m = 0;
                else {
                    jb_shl(&B, (int)(-shift));
                    m = jb_div_round_u64(&A, &B);
                }
            }
            if (m == 0)
                bits = neg ? (UINT64_C(1) << 63) : 0;
            else if (m >= (UINT64_C(1) << 52))
                bits = (neg ? (UINT64_C(1) << 63) : 0) |
                       (UINT64_C(1) << 52) | (m - (UINT64_C(1) << 52));
            else
                bits = (neg ? (UINT64_C(1) << 63) : 0) | m;
            *out = bits_to_double(bits);
            return 1;
        }
    }
}

static const uint64_t p10_tab[19] = {
    1ULL,
    10ULL,
    100ULL,
    1000ULL,
    10000ULL,
    100000ULL,
    1000000ULL,
    10000000ULL,
    100000000ULL,
    1000000000ULL,
    10000000000ULL,
    100000000000ULL,
    1000000000000ULL,
    10000000000000ULL,
    100000000000000ULL,
    1000000000000000ULL,
    10000000000000000ULL,
    100000000000000000ULL,
    1000000000000000000ULL
};

static int compute_q18(uint64_t mant, int e2, int n, uint64_t *q, int *remnz) {
    int scale = 18 - n;
    int p2 = e2 + scale;
    int p5 = scale;
    JBig N, Q;

    jb_from_u64(&N, mant);
    jb_from_u64(&Q, 1);
    if (p2 >= 0) {
        if (p2 >= JB_LIMBS * 32)
            return 0;
        jb_shl(&N, p2);
    } else {
        if (-p2 >= JB_LIMBS * 32)
            return 0;
        jb_shl(&Q, -p2);
    }
    if (p5 >= 0)
        pow5_u64_mul(&N, p5);
    else
        pow5_u64_mul(&Q, -p5);
    jb_divmod_u64(&N, &Q, q, remnz);
    return 1;
}

static int candidate_ok(uint64_t cand, long e10, uint64_t want_abs) {
    char buf[48];
    char tmp[24];
    int n = 0, tn = 0;
    uint64_t v = cand;
    double d;

    if (cand == 0)
        return 0;
    while (v > 0) {
        tmp[tn++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (tn > 0)
        buf[n++] = tmp[--tn];
    buf[n++] = 'e';
    if (e10 < 0) {
        buf[n++] = '-';
        e10 = -e10;
    }
    if (e10 == 0) {
        buf[n++] = '0';
    } else {
        char eb[24];
        int en = 0;
        while (e10 > 0) {
            eb[en++] = (char)('0' + (e10 % 10));
            e10 /= 10;
        }
        while (en > 0)
            buf[n++] = eb[--en];
    }
    if (!scj_parse_f64(buf, (size_t)n, &d))
        return 0;
    return (double_to_bits(d) & ~(UINT64_C(1) << 63)) == want_abs;
}

static void normalize_candidate(uint64_t *cand, int p, int base_n,
                                uint64_t *out_q, int *out_n, int *out_len) {
    uint64_t q = *cand;
    int np = p;
    int n = base_n;
    int i, len = 0;

    if (q >= p10_tab[p]) {
        q /= 10;
        n++;
    }
    while (np > 0 && q % 10 == 0) {
        q /= 10;
        np--;
    }
    *out_q = q;
    *out_n = n;
    {
        uint64_t t = q;
        while (t > 0) {
            len++;
            t /= 10;
        }
    }
    if (len == 0)
        len = 1;
    (void)i;
    *out_len = len;
}

size_t scj_fmt_f64(double x, char *out, size_t cap) {
    uint64_t bits = double_to_bits(x);
    int neg = (int)(bits >> 63);
    uint64_t abits = bits & ~(UINT64_C(1) << 63);
    char buf[96];
    size_t o = 0;
    uint32_t expf;
    uint64_t frac, mant;
    int e2, E, n, found = 0, chosen_n = 0, chosen_len = 0;
    uint64_t q18 = 0, chosen_q = 0;
    int remnz = 0;
    char ds[24];
    int dn = 0, i;
    long approx;

    if (abits == 0) {
        const char *z = neg ? "-0.0" : "0.0";
        size_t zl = neg ? 4u : 3u;
        if (cap > 0) {
            size_t cp = zl < cap ? zl : cap;
            memcpy(out, z, cp);
        }
        return zl;
    }
    expf = (uint32_t)((abits >> 52) & 0x7FFu);
    frac = abits & ((UINT64_C(1) << 52) - 1);
    if (expf == 0) {
        uint32_t t = (uint32_t)frac;
        int hb = 0;
        uint64_t tt = frac;
        while (tt) {
            hb++;
            tt >>= 1;
        }
        mant = frac;
        E = hb - 1 - 1074;
        e2 = -1074;
        (void)t;
    } else {
        mant = (UINT64_C(1) << 52) | frac;
        E = (int)expf - 1023;
        e2 = (int)expf - 1075;
    }
    approx = ((long)E * 30103L) / 100000L;
    if (E < 0 && (((long)E * 30103L) % 100000L) != 0)
        approx--;
    n = (int)approx + 1;
    for (i = 0; i < 4; i++) {
        if (!compute_q18(mant, e2, n, &q18, &remnz))
            break;
        if (q18 >= p10_tab[18]) {
            n++;
            continue;
        }
        if (q18 < p10_tab[17]) {
            n--;
            continue;
        }
        break;
    }
    for (int p = 1; p <= 17 && !found; p++) {
        uint64_t div = p10_tab[18 - p];
        uint64_t fl = q18 / div;
        uint64_t rem = q18 % div;
        int up;
        uint64_t ca, cb;
        int norm_n, norm_len;
        uint64_t norm_q;

        if (rem * 2 > div)
            up = 1;
        else if (rem * 2 < div)
            up = 0;
        else
            up = remnz || (fl & 1u);
        ca = fl + (up ? 1u : 0u);
        cb = up ? fl : fl + 1u;
        if (candidate_ok(ca, (long)n - p, abits)) {
            normalize_candidate(&ca, p, n, &norm_q, &norm_n, &norm_len);
            chosen_q = norm_q;
            chosen_n = norm_n;
            chosen_len = norm_len;
            found = 1;
        } else if (candidate_ok(cb, (long)n - p, abits)) {
            normalize_candidate(&cb, p, n, &norm_q, &norm_n, &norm_len);
            chosen_q = norm_q;
            chosen_n = norm_n;
            chosen_len = norm_len;
            found = 1;
        }
    }
    if (!found) {
        uint64_t div = p10_tab[18 - 17];
        uint64_t ca = q18 / div;
        int norm_n, norm_len;
        uint64_t norm_q;
        normalize_candidate(&ca, 17, n, &norm_q, &norm_n, &norm_len);
        chosen_q = norm_q;
        chosen_n = norm_n;
        chosen_len = norm_len;
    }
    {
        uint64_t t = chosen_q;
        while (t > 0) {
            ds[dn++] = (char)('0' + (t % 10));
            t /= 10;
        }
        if (dn == 0)
            ds[dn++] = '0';
        for (i = 0; i < dn / 2; i++) {
            char c = ds[i];
            ds[i] = ds[dn - 1 - i];
            ds[dn - 1 - i] = c;
        }
        (void)chosen_len;
    }
    if (neg)
        buf[o++] = '-';
    if (chosen_n >= -5 && chosen_n <= 21) {
        if (chosen_n <= 0) {
            buf[o++] = '0';
            buf[o++] = '.';
            for (i = 0; i < -chosen_n; i++)
                buf[o++] = '0';
            for (i = 0; i < dn; i++)
                buf[o++] = ds[i];
        } else if (chosen_n >= dn) {
            for (i = 0; i < dn; i++)
                buf[o++] = ds[i];
            for (i = 0; i < chosen_n - dn; i++)
                buf[o++] = '0';
            buf[o++] = '.';
            buf[o++] = '0';
        } else {
            for (i = 0; i < chosen_n; i++)
                buf[o++] = ds[i];
            buf[o++] = '.';
            for (i = chosen_n; i < dn; i++)
                buf[o++] = ds[i];
        }
    } else {
        int e = chosen_n - 1;
        buf[o++] = ds[0];
        if (dn > 1) {
            buf[o++] = '.';
            for (i = 1; i < dn; i++)
                buf[o++] = ds[i];
        }
        buf[o++] = 'e';
        if (e < 0) {
            buf[o++] = '-';
            e = -e;
        }
        {
            char eb[16];
            int en = 0;
            if (e == 0)
                eb[en++] = '0';
            while (e > 0) {
                eb[en++] = (char)('0' + (e % 10));
                e /= 10;
            }
            while (en > 0)
                buf[o++] = eb[--en];
        }
    }
    if (cap > 0) {
        size_t cp = o < cap ? o : cap;
        memcpy(out, buf, cp);
    }
    return o;
}
