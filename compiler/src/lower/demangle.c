#include "lower/mangle.h"

#include <string.h>

/* The encoding is recursive only through G frames; this bounds a hostile
   input without limiting any name the mangler can produce. */
#define DW_DEPTH_MAX 128

typedef struct {
    char *out;
    size_t cap, n;
} Dst;

typedef struct {
    const char *s;
    size_t n, i;
} Src;

static void dw_put(Dst *d, const char *s, size_t n) {
    size_t room, take;

    if (d->cap == 0)
        return;
    room = d->cap - 1 - d->n;
    take = n < room ? n : room;
    if (take != 0) {
        memcpy(d->out + d->n, s, take);
        d->n += take;
    }
}
static void dw_putc(Dst *d, char c) {
    dw_put(d, &c, 1);
}


static void dw_finish(Dst *d) {
    if (d->cap != 0)
        d->out[d->n] = 0;
}

static bool rd_uint(Src *p, uint64_t *v) {
    uint64_t x = 0;
    size_t i = p->i;
    bool any = false;

    while (i < p->n && p->s[i] >= '0' && p->s[i] <= '9') {
        unsigned d = (unsigned)(p->s[i] - '0');

        if (x > (UINT64_MAX - d) / 10)
            return false;
        x = x * 10 + d;
        i++;
        any = true;
    }
    if (!any)
        return false;
    p->i = i;
    *v = x;
    return true;
}

static bool rd_text(Src *p, size_t *off, size_t *len) {
    uint64_t n;

    if (!rd_uint(p, &n))
        return false;
    if (n > (uint64_t)(p->n - p->i))
        return false;
    *off = p->i;
    *len = (size_t)n;
    p->i += (size_t)n;
    return true;
}

/* Q70 writes '-' as "_2d"; the same sequence in a real name decodes alike. */
static void put_id(Dst *d, const char *s, size_t n) {
    size_t i = 0;

    while (i < n) {
        if (i + 2 < n && s[i] == '_' && s[i + 1] == '2' && s[i + 2] == 'd') {
            dw_putc(d, '-');
            i += 3;
        } else {
            dw_putc(d, s[i]);
            i++;
        }
    }
}

static void put_sep(Dst *d, bool *first) {
    if (!*first)
        dw_putc(d, '.');
    *first = false;
}

static bool is_comp(char c) {
    return c == 'F' || c == 'T' || c == 'M' || c == 'H';
}

static bool parse_gen(Src *p, Dst *d, int depth);

static bool parse_path(Src *p, Dst *d, int depth, bool multi) {
    bool first = true, got = false;
    size_t off, len;

    while (p->i < p->n && p->s[p->i] == 'U') {
        p->i++;
        if (!rd_text(p, &off, &len))
            return false;
        put_sep(d, &first);
        put_id(d, p->s + off, len);
        got = true;
    }
    if (p->i >= p->n || !is_comp(p->s[p->i]))
        return false;
    for (;;) {
        p->i++;
        if (!rd_text(p, &off, &len))
            return false;
        put_sep(d, &first);
        put_id(d, p->s + off, len);
        got = true;
        if (!multi || p->i >= p->n || !is_comp(p->s[p->i]))
            break;
    }
    if (p->i < p->n && p->s[p->i] == 'G') {
        if (!parse_gen(p, d, depth + 1))
            return false;
    }
    return got;
}

static bool parse_const(Src *p, Dst *d) {
    uint64_t v;
    bool neg = false;
    size_t i;

    if (p->i < p->n && p->s[p->i] == 'n') {
        neg = true;
        p->i++;
    }
    i = p->i;
    if (!rd_uint(p, &v))
        return false;
    if (neg)
        dw_putc(d, '-');
    dw_put(d, p->s + i, p->i - i);
    return true;
}

static bool parse_gen(Src *p, Dst *d, int depth) {
    bool first = true;
    size_t off, len;

    if (depth > DW_DEPTH_MAX)
        return false;
    p->i++;
    dw_putc(d, '<');
    while (p->i < p->n && p->s[p->i] != 'E') {
        char c = p->s[p->i];

        if (!first)
            dw_put(d, ", ", 2);
        first = false;
        if (c == 'P') {
            p->i++;
            if (!rd_text(p, &off, &len))
                return false;
            dw_put(d, p->s + off, len);
        } else if (c == 'C') {
            p->i++;
            if (!parse_const(p, d))
                return false;
        } else if (!parse_path(p, d, depth + 1, false)) {
            return false;
        }
    }
    if (p->i >= p->n || p->s[p->i] != 'E')
        return false;
    p->i++;
    dw_putc(d, '>');
    return true;
}

size_t demangle(const char *name, char *out, size_t cap) {
    Dst d;
    size_t len;
    Src p;

    d.out = out;
    d.cap = cap;
    d.n = 0;
    if (name == NULL) {
        dw_finish(&d);
        return d.n;
    }
    len = strlen(name);
    if (len >= 3 && memcmp(name, "sc_", 3) == 0) {
        p.s = name + 3;
        p.n = len - 3;
        p.i = 0;
        if (parse_path(&p, &d, 0, true) && p.i == p.n) {
            dw_finish(&d);
            return d.n;
        }
        d.n = 0;
    }
    dw_put(&d, name, len);
    dw_finish(&d);
    return d.n;
}
