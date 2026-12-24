#include "dyn_priv.h"

#include <stdlib.h>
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


/* ---- Dynamic-file lowering helpers (spec/dyn.md §3 rule 3) ---- */

static int dyn_name_is(const char *name, size_t n, const char *lit) {
    size_t m = strlen(lit);
    return name != NULL && n == m && memcmp(name, lit, n) == 0;
}

static sc_dyn dyn_list_or_trap(sc_dyn d) {
    if (d.tag != SC_DYN_LIST)
        scd_trap_tag("List", d.tag);
    return d;
}

static sc_dyn dyn_map_or_trap(sc_dyn d) {
    if (d.tag != SC_DYN_MAP)
        scd_trap_tag("Map", d.tag);
    return d;
}

sc_dyn sc_dyn_index_get(sc_dyn d, sc_dyn key) {
    if (d.tag == SC_DYN_LIST) {
        int64_t k = 0;
        if (!sc_dyn_try_int(key, &k))
            scd_trap_msg("dyn index: list key must be Int");
        if (k < 0)
            scd_trap_msg("dyn index: list index out of range");
        return sc_dyn_list_get((const sc_dyn_list_t *)d.v.p, (size_t)k);
    }
    if (d.tag == SC_DYN_MAP) {
        size_t n = 0;
        const char *ks;
        if (key.tag != SC_DYN_STR)
            scd_trap_tag("Str key", key.tag);
        ks = sc_dyn_as_str(key, &n);
        return sc_dyn_map_get((const sc_dyn_map_t *)d.v.p, ks, n);
    }
    scd_trap_msg("dyn index: tag is not List or Map");
    return sc_dyn_null();
}

void sc_dyn_index_set(sc_dyn d, sc_dyn key, sc_dyn val) {
    if (d.tag == SC_DYN_LIST) {
        int64_t k = 0;
        if (!sc_dyn_try_int(key, &k))
            scd_trap_msg("dyn index: list key must be Int");
        if (k < 0)
            scd_trap_msg("dyn index: list index out of range");
        sc_dyn_list_set((sc_dyn_list_t *)d.v.p, (size_t)k, val);
        return;
    }
    if (d.tag == SC_DYN_MAP) {
        if (key.tag != SC_DYN_STR)
            scd_trap_tag("Str key", key.tag);
        sc_dyn_map_set((sc_dyn_map_t *)d.v.p, key, val);
        return;
    }
    scd_trap_msg("dyn index: tag is not List or Map");
}

typedef struct ScDynCopyPath {
    const void **v;
    size_t n;
    size_t cap;
} ScDynCopyPath;

static void copy_path_push(ScDynCopyPath *cp, const void *p) {
    size_t i;
    for (i = 0; i < cp->n; i++)
        if (cp->v[i] == p)
            scd_trap_msg("dyn.deep_copy: cyclic structure");
    if (cp->n == cp->cap) {
        size_t ncap = cp->cap * 2u;
        const void **nv = (const void **)realloc(cp->v, ncap * sizeof *nv);
        if (!nv)
            scd_trap_msg("out of memory");
        cp->v = nv;
        cp->cap = ncap;
    }
    cp->v[cp->n++] = p;
}

static sc_dyn dyn_deep_copy_rec(sc_dyn d, ScDynCopyPath *cp) {
    if (d.tag == SC_DYN_LIST) {
        const sc_dyn_list_t *old = (const sc_dyn_list_t *)d.v.p;
        sc_dyn out = sc_dyn_list_new();
        sc_dyn_list_t *np = (sc_dyn_list_t *)out.v.p;
        size_t i, n = sc_dyn_list_len(old);
        copy_path_push(cp, old);
        for (i = 0; i < n; i++)
            sc_dyn_list_push(np, dyn_deep_copy_rec(sc_dyn_list_get(old, i), cp));
        cp->n--;
        return out;
    }
    if (d.tag == SC_DYN_MAP) {
        const sc_dyn_map_t *old = (const sc_dyn_map_t *)d.v.p;
        sc_dyn out = sc_dyn_map_new();
        sc_dyn_map_t *np = (sc_dyn_map_t *)out.v.p;
        size_t i, n = sc_dyn_map_len(old);
        copy_path_push(cp, old);
        for (i = 0; i < n; i++) {
            const char *kp = NULL;
            size_t kn = 0;
            sc_dyn v;
            memset(&v, 0, sizeof v);
            sc_dyn_map_entry_at(old, i, &kp, &kn, &v);
            sc_dyn_map_set_str(np, kp, kn, dyn_deep_copy_rec(v, cp));
        }
        cp->n--;
        return out;
    }
    return d;
}

sc_dyn sc_dyn_deep_copy(sc_dyn d) {
    ScDynCopyPath cp;
    sc_dyn out;
    cp.cap = 64u;
    cp.n = 0;
    cp.v = (const void **)malloc(cp.cap * sizeof *cp.v);
    if (!cp.v)
        scd_trap_msg("out of memory");
    out = dyn_deep_copy_rec(d, &cp);
    free(cp.v);
    return out;
}

/* the language HostVtable on the side:
 *   { Dyn (*invoke)(ptr void, str, []Dyn); void (*finalize)(ptr void); }
 * str and []Dyn are two-word structs by value; the layouts below match the
 * generated the language C ABI (sc_str and slice<Dyn>). */
typedef struct sc_dyn_host_str {
    const uint8_t *ptr;
    size_t len;
} sc_dyn_host_str;

typedef struct sc_dyn_host_slice {
    sc_dyn *ptr;
    size_t len;
} sc_dyn_host_slice;

typedef struct sc_dyn_host_vtable {
    sc_dyn (*invoke)(void *, sc_dyn_host_str, sc_dyn_host_slice);
    void (*finalize)(void *);
} sc_dyn_host_vtable;

static size_t dyn_len(sc_dyn d) {
    if (d.tag == SC_DYN_LIST)
        return sc_dyn_list_len((const sc_dyn_list_t *)d.v.p);
    if (d.tag == SC_DYN_MAP)
        return sc_dyn_map_len((const sc_dyn_map_t *)d.v.p);
    if (d.tag == SC_DYN_STR) {
        size_t n = 0;
        (void)sc_dyn_as_str(d, &n);
        return n;
    }
    scd_trap_msg("dyn.len: tag is not List, Map or Str");
    return 0;
}

sc_dyn sc_dyn_invoke(sc_dyn d, const char *name, size_t name_len,
                     const sc_dyn *args, size_t nargs) {
    if (d.tag == SC_DYN_HOST) {
        const void *vtp = NULL;
        void *p = sc_dyn_host_parts(d, &vtp);
        const sc_dyn_host_vtable *vt = (const sc_dyn_host_vtable *)vtp;
        sc_dyn_host_str nm;
        sc_dyn_host_slice sl;
        if (!vt)
            scd_trap_msg("dyn.invoke: host object has no vtable");
        nm.ptr = (const uint8_t *)name;
        nm.len = name_len;
        sl.ptr = (sc_dyn *)args;
        sl.len = nargs;
        return vt->invoke(p, nm, sl);
    }
    if (dyn_name_is(name, name_len, "len"))
        return sc_dyn_from_int((int64_t)dyn_len(d));
    if (dyn_name_is(name, name_len, "keys")) {
        sc_dyn md = dyn_map_or_trap(d);
        return sc_dyn_map_keys((const sc_dyn_map_t *)md.v.p);
    }
    if (dyn_name_is(name, name_len, "push")) {
        sc_dyn ld = dyn_list_or_trap(d);
        if (nargs != 1)
            scd_trap_msg("dyn.invoke: push expects 1 argument");
        sc_dyn_list_push((sc_dyn_list_t *)ld.v.p, args[0]);
        return sc_dyn_null();
    }
    if (dyn_name_is(name, name_len, "pop")) {
        sc_dyn ld = dyn_list_or_trap(d);
        if (sc_dyn_list_len((const sc_dyn_list_t *)ld.v.p) == 0)
            return sc_dyn_null();
        return sc_dyn_list_pop((sc_dyn_list_t *)ld.v.p);
    }
    if (dyn_name_is(name, name_len, "insert_at")) {
        sc_dyn ld = dyn_list_or_trap(d);
        int64_t k = 0;
        if (nargs != 2)
            scd_trap_msg("dyn.invoke: insert_at expects 2 arguments");
        if (!sc_dyn_try_int(args[0], &k))
            scd_trap_msg("dyn.invoke: insert_at index must be Int");
        if (k < 0)
            scd_trap_msg("dyn.invoke: negative list index");
        sc_dyn_list_insert_at((sc_dyn_list_t *)ld.v.p, (size_t)k, args[1]);
        return sc_dyn_null();
    }
    if (dyn_name_is(name, name_len, "remove")) {
        if (nargs != 1)
            scd_trap_msg("dyn.invoke: remove expects 1 argument");
        if (d.tag == SC_DYN_LIST) {
            int64_t k = 0;
            const sc_dyn_list_t *l = (const sc_dyn_list_t *)d.v.p;
            if (!sc_dyn_try_int(args[0], &k) || k < 0 ||
                (size_t)k >= sc_dyn_list_len(l))
                return sc_dyn_null();
            return sc_dyn_list_remove((sc_dyn_list_t *)d.v.p, (size_t)k);
        }
        if (d.tag == SC_DYN_MAP) {
            size_t kn = 0;
            const char *ks;
            sc_dyn out;
            if (args[0].tag != SC_DYN_STR)
                return sc_dyn_null();
            ks = sc_dyn_as_str(args[0], &kn);
            memset(&out, 0, sizeof out);
            if (sc_dyn_map_remove((sc_dyn_map_t *)d.v.p, ks, kn, &out))
                return out;
            return sc_dyn_null();
        }
        scd_trap_msg("dyn.remove: tag is not List or Map");
        return sc_dyn_null();
    }
    if (dyn_name_is(name, name_len, "at")) {
        if (nargs != 1)
            scd_trap_msg("dyn.invoke: at expects 1 argument");
        if (d.tag == SC_DYN_LIST) {
            int64_t k = 0;
            sc_dyn out;
            const sc_dyn_list_t *l = (const sc_dyn_list_t *)d.v.p;
            if (!sc_dyn_try_int(args[0], &k) || k < 0)
                return sc_dyn_null();
            memset(&out, 0, sizeof out);
            if (sc_dyn_list_at(l, (size_t)k, &out))
                return out;
            return sc_dyn_null();
        }
        if (d.tag == SC_DYN_MAP) {
            size_t kn = 0;
            const char *ks;
            sc_dyn out;
            if (args[0].tag != SC_DYN_STR)
                return sc_dyn_null();
            ks = sc_dyn_as_str(args[0], &kn);
            memset(&out, 0, sizeof out);
            if (sc_dyn_map_at((const sc_dyn_map_t *)d.v.p, ks, kn, &out))
                return out;
            return sc_dyn_null();
        }
        return sc_dyn_null();
    }
    if (dyn_name_is(name, name_len, "deep_copy"))
        return sc_dyn_deep_copy(d);
    scd_trap_msg("dyn.invoke: no method");
    return sc_dyn_null();
}

sc_dyn sc_dyn_get_prop(sc_dyn d, const char *name, size_t name_len) {
    if (dyn_name_is(name, name_len, "len"))
        return sc_dyn_from_int((int64_t)dyn_len(d));
    scd_trap_msg("dyn.get_prop: no property");
    return sc_dyn_null();
}
