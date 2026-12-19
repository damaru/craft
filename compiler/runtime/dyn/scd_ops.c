#include "dyn_priv.h"

#include <string.h>

/* Exact mathematical comparison between int64_t `i` and IEEE 754 double `f`
 * (spec/lib/dyn.md §6.5):
 * Returns -1 if i < f, 0 if i == f, +1 if i > f, 2 if f is NaN. */
static int cmp_int_float(int64_t i, double f) {
    uint64_t u;
    int e;

    memcpy(&u, &f, sizeof u);
    e = (int)((u >> 52) & 0x7FFu);
    if (e == 0x7FF) {
        if ((u & UINT64_C(0x000FFFFFFFFFFFFF)) != 0)
            return 2; /* NaN */
        return (u & UINT64_C(0x8000000000000000)) ? 1 : -1; /* -Inf / +Inf */
    }
    /* Exact bounds of int64_t: [-2^63, 2^63 - 1].
     * -9223372036854775808.0 == -2^63 is exact in f64; +2^63 == 9223372036854775808.0 is exact. */
    if (f < -9223372036854775808.0)
        return 1;
    if (f >= 9223372036854775808.0)
        return -1;
    /* Now f is in [-2^63, 2^63). Truncating to int64_t is exact when f is integral. */
    {
        int64_t fi = (int64_t)f;
        double back = (double)fi;
        if (back == f) {
            if (i < fi) return -1;
            if (i > fi) return 1;
            return 0;
        }
        /* f has a fractional part: if f > 0, fi < f < fi + 1; if f < 0, fi - 1 < f < fi. */
        if (f > back) {
            return (i <= fi) ? -1 : 1;
        } else {
            return (i >= fi) ? 1 : -1;
        }
    }
}

static int deep_eq_rec(sc_dyn a, sc_dyn b, unsigned depth) {
    if (depth > 1024u)
        scd_trap_msg("cyclic structure");

    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_FLOAT)
        return cmp_int_float(a.v.i, b.v.f) == 0;
    if (a.tag == SC_DYN_FLOAT && b.tag == SC_DYN_INT)
        return cmp_int_float(b.v.i, a.v.f) == 0;
    if (a.tag != b.tag)
        return 0;

    switch (a.tag) {
    case SC_DYN_NULL:
        return 1;
    case SC_DYN_BOOL:
        return a.aux == b.aux;
    case SC_DYN_INT:
        return a.v.i == b.v.i;
    case SC_DYN_FLOAT:
        return a.v.f == b.v.f; /* IEEE == (NaN != NaN, -0.0 == +0.0) */
    case SC_DYN_STR:
        return a.aux == b.aux && (a.aux == 0 || memcmp(a.v.s, b.v.s, a.aux) == 0);
    case SC_DYN_LIST: {
        const sc_dyn_list_t *la = (const sc_dyn_list_t *)a.v.p;
        const sc_dyn_list_t *lb = (const sc_dyn_list_t *)b.v.p;
        size_t i;
        if (la == lb) return 1;
        if (!la || !lb || la->len != lb->len) return 0;
        for (i = 0; i < la->len; i++)
            if (!deep_eq_rec(la->data[i], lb->data[i], depth + 1u))
                return 0;
        return 1;
    }
    case SC_DYN_MAP: {
        const sc_dyn_map_t *ma = (const sc_dyn_map_t *)a.v.p;
        const sc_dyn_map_t *mb = (const sc_dyn_map_t *)b.v.p;
        size_t i;
        if (ma == mb) return 1;
        if (!ma || !mb || ma->len != mb->len) return 0;
        for (i = 0; i < ma->len; i++) {
            sc_dyn bv;
            if (!sc_dyn_map_at(mb, ma->entries[i].key, ma->entries[i].klen, &bv))
                return 0;
            if (!deep_eq_rec(ma->entries[i].val, bv, depth + 1u))
                return 0;
        }
        return 1;
    }
    case SC_DYN_FN:
    case SC_DYN_HOST:
        return a.v.p == b.v.p;
    default:
        return 0;
    }
}

int sc_dyn_deep_eq(sc_dyn a, sc_dyn b) {
    return deep_eq_rec(a, b, 0);
}

int sc_dyn_lt(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT)
        return a.v.i < b.v.i;
    if (a.tag == SC_DYN_FLOAT && b.tag == SC_DYN_FLOAT)
        return a.v.f < b.v.f;
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_FLOAT)
        return cmp_int_float(a.v.i, b.v.f) == -1;
    if (a.tag == SC_DYN_FLOAT && b.tag == SC_DYN_INT)
        return cmp_int_float(b.v.i, a.v.f) == 1;
    if (a.tag == SC_DYN_STR && b.tag == SC_DYN_STR) {
        size_t m = a.aux < b.aux ? a.aux : b.aux;
        int c = m ? memcmp(a.v.s, b.v.s, m) : 0;
        return c < 0 || (c == 0 && a.aux < b.aux);
    }
    scd_trap_binop("<", a.tag, b.tag);
    return 0;
}

int sc_dyn_le(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT)
        return a.v.i <= b.v.i;
    if (a.tag == SC_DYN_FLOAT && b.tag == SC_DYN_FLOAT)
        return a.v.f <= b.v.f;
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_FLOAT) {
        int c = cmp_int_float(a.v.i, b.v.f);
        return c == -1 || c == 0;
    }
    if (a.tag == SC_DYN_FLOAT && b.tag == SC_DYN_INT) {
        int c = cmp_int_float(b.v.i, a.v.f);
        return c == 1 || c == 0;
    }
    if (a.tag == SC_DYN_STR && b.tag == SC_DYN_STR) {
        size_t m = a.aux < b.aux ? a.aux : b.aux;
        int c = m ? memcmp(a.v.s, b.v.s, m) : 0;
        return c < 0 || (c == 0 && a.aux <= b.aux);
    }
    scd_trap_binop("<=", a.tag, b.tag);
    return 0;
}

sc_dyn sc_dyn_add(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT)
        return sc_dyn_from_int((int64_t)((uint64_t)a.v.i + (uint64_t)b.v.i));
    if ((a.tag == SC_DYN_INT || a.tag == SC_DYN_FLOAT) &&
        (b.tag == SC_DYN_INT || b.tag == SC_DYN_FLOAT))
        return sc_dyn_from_float(sc_dyn_to_f64(a) + sc_dyn_to_f64(b));
    if (a.tag == SC_DYN_STR && b.tag == SC_DYN_STR) {
        size_t tot = (size_t)a.aux + (size_t)b.aux;
        char *buf;
        sc_dyn r;
        if (tot > UINT32_MAX)
            scd_trap_msg("string concatenation exceeds 2^32-1 bytes");
        buf = (char *)sc_gc_alloc(tot + 1u);
        if (a.aux) memcpy(buf, a.v.s, a.aux);
        if (b.aux) memcpy(buf + a.aux, b.v.s, b.aux);
        buf[tot] = '\0';
        memset(&r, 0, sizeof r);
        r.tag = SC_DYN_STR;
        r.aux = (uint32_t)tot;
        r.v.s = buf;
        return r;
    }
    scd_trap_binop("+", a.tag, b.tag);
    return sc_dyn_null();
}

sc_dyn sc_dyn_sub(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT)
        return sc_dyn_from_int((int64_t)((uint64_t)a.v.i - (uint64_t)b.v.i));
    if ((a.tag == SC_DYN_INT || a.tag == SC_DYN_FLOAT) &&
        (b.tag == SC_DYN_INT || b.tag == SC_DYN_FLOAT))
        return sc_dyn_from_float(sc_dyn_to_f64(a) - sc_dyn_to_f64(b));
    scd_trap_binop("-", a.tag, b.tag);
    return sc_dyn_null();
}

sc_dyn sc_dyn_mul(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT)
        return sc_dyn_from_int((int64_t)((uint64_t)a.v.i * (uint64_t)b.v.i));
    if ((a.tag == SC_DYN_INT || a.tag == SC_DYN_FLOAT) &&
        (b.tag == SC_DYN_INT || b.tag == SC_DYN_FLOAT))
        return sc_dyn_from_float(sc_dyn_to_f64(a) * sc_dyn_to_f64(b));
    scd_trap_binop("*", a.tag, b.tag);
    return sc_dyn_null();
}

sc_dyn sc_dyn_div(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT) {
        if (b.v.i == 0)
            sc_trap("dyn", 0, 0, SC_TRAP_DIV_ZERO);
        if (a.v.i == INT64_MIN && b.v.i == -1)
            sc_trap("dyn", 0, 0, SC_TRAP_DIV_OVERFLOW);
        return sc_dyn_from_int(a.v.i / b.v.i);
    }
    if ((a.tag == SC_DYN_INT || a.tag == SC_DYN_FLOAT) &&
        (b.tag == SC_DYN_INT || b.tag == SC_DYN_FLOAT))
        return sc_dyn_from_float(sc_dyn_to_f64(a) / sc_dyn_to_f64(b));
    scd_trap_binop("/", a.tag, b.tag);
    return sc_dyn_null();
}

sc_dyn sc_dyn_rem(sc_dyn a, sc_dyn b) {
    if (a.tag == SC_DYN_INT && b.tag == SC_DYN_INT) {
        if (b.v.i == 0)
            sc_trap("dyn", 0, 0, SC_TRAP_REM_ZERO);
        if (a.v.i == INT64_MIN && b.v.i == -1)
            return sc_dyn_from_int(0);
        return sc_dyn_from_int(a.v.i % b.v.i);
    }
    scd_trap_binop("%", a.tag, b.tag);
    return sc_dyn_null();
}

sc_dyn sc_dyn_neg(sc_dyn a) {
    if (a.tag == SC_DYN_INT)
        return sc_dyn_from_int((int64_t)(0u - (uint64_t)a.v.i));
    if (a.tag == SC_DYN_FLOAT)
        return sc_dyn_from_float(-a.v.f);
    scd_trap_tag("Int or Float", a.tag);
    return sc_dyn_null();
}
