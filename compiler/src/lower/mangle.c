#include "lower/m6b_int.h"

#include <inttypes.h>
#include <string.h>

static void mg_reserve(Mangler *m, size_t need) {
    size_t c;

    if (need <= m->cap)
        return;
    c = m->cap ? m->cap * 2 : 64;
    while (c < need)
        c *= 2;
    char *np = arena_alloc(m->a, c);
    if (m->n != 0)
        memcpy(np, m->p, m->n);
    m->p = np;
    m->cap = c;
}

static void mg_putc(Mangler *m, char c) {
    mg_reserve(m, m->n + 2);
    m->p[m->n++] = c;
    m->p[m->n] = 0;
}

static void mg_putn(Mangler *m, const char *s, size_t n) {
    mg_reserve(m, m->n + n + 1);
    memcpy(m->p + m->n, s, n);
    m->n += n;
    m->p[m->n] = 0;
}

static void mg_putu(Mangler *m, uint64_t v) {
    char buf[24];
    int i = (int)sizeof buf;

    do {
        buf[--i] = (char)('0' + (v % 10));
        v /= 10;
    } while (v != 0);
    mg_putn(m, buf + i, sizeof buf - (size_t)i);
}

Mangler *mg_new(Arena *a) {
    Mangler *m = arena_alloc(a, sizeof *m);

    m->a = a;
    mg_reserve(m, 16);
    return m;
}

void mg_reset(Mangler *m) {
    m->n = 0;
    if (m->p)
        m->p[0] = 0;
}

static void mg_tagged(Mangler *m, char tag, const char *ident, size_t n) {
    mg_putc(m, tag);
    mg_putu(m, n);
    mg_putn(m, ident, n);
}

/* Q70: '-' is written as "_2d", so the length prefix counts the encoded text. */
void mg_unit_path(Mangler *m, const char *canon) {
    const char *p = canon;

    while (*p) {
        const char *s;
        size_t n, enc, i;

        while (*p == '/' || *p == '.')
            p++;
        if (!*p)
            break;
        s = p;
        while (*p && *p != '/' && *p != '.')
            p++;
        n = (size_t)(p - s);
        enc = n;
        for (i = 0; i < n; i++)
            if (s[i] == '-')
                enc += 2;
        mg_putc(m, (char)MK_UNIT);
        mg_putu(m, enc);
        for (i = 0; i < n; i++) {
            if (s[i] == '-')
                mg_putn(m, "_2d", 3);
            else
                mg_putc(m, s[i]);
        }
    }
}

void mg_comp(Mangler *m, MangleKind k, const char *ident) {
    mg_tagged(m, (char)k, ident, strlen(ident));
}

void mg_gen_begin(Mangler *m) {
    mg_putc(m, 'G');
}

void mg_arg_type(Mangler *m, const char *mangled_no_prefix) {
    const char *s = mangled_no_prefix;

    if (strncmp(s, MG_PREFIX, 3) == 0)
        s += 3;
    mg_putn(m, s, strlen(s));
}

void mg_arg_prim(Mangler *m, const char *name) {
    mg_tagged(m, 'P', name, strlen(name));
}

void mg_arg_const(Mangler *m, int64_t v, bool is_unsigned) {
    uint64_t u;

    mg_putc(m, 'C');
    if (!is_unsigned && v < 0) {
        mg_putc(m, 'n');
        u = (uint64_t)(-(v + 1)) + 1;   /* INT64_MIN has no positive int64_t */
    } else {
        u = (uint64_t)v;
    }
    mg_putu(m, u);
}

void mg_helper(Mangler *m, const char *op) {
    mg_tagged(m, (char)MK_HELPER, op, strlen(op));
}

void mg_gen_end(Mangler *m) {
    mg_putc(m, 'E');
}

const char *mg_finish(Mangler *m) {
    size_t pfx = sizeof MG_PREFIX - 1;
    char *out = arena_alloc(m->a, pfx + m->n + 1);

    memcpy(out, MG_PREFIX, pfx);
    if (m->n != 0)
        memcpy(out + pfx, m->p, m->n);
    out[pfx + m->n] = 0;
    return out;
}
