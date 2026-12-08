#include "strbuf.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static void sb_reserve(Sb *b, size_t need) {
    if (need > b->cap) {
        size_t c = b->cap ? b->cap : 16;
        while (c < need)
            c *= 2;
        b->p = xrealloc(b->p, c);
        b->cap = c;
    }
}

void sb_init(Sb *b) {
    b->p = NULL;
    b->n = b->cap = 0;
}

void sb_putc(Sb *b, char c) {
    sb_reserve(b, b->n + 2);
    b->p[b->n++] = c;
    b->p[b->n] = 0;
}

void sb_putn(Sb *b, const char *s, size_t n) {
    sb_reserve(b, b->n + n + 1);
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

void sb_puts(Sb *b, const char *s) {
    sb_putn(b, s, strlen(s));
}

void sb_printf(Sb *b, const char *fmt, ...) {
    va_list ap, cp;
    va_start(ap, fmt);
    va_copy(cp, ap);
    int n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0) {
        va_end(ap);
        return;
    }
    sb_reserve(b, b->n + (size_t)n + 1);
    vsnprintf(b->p + b->n, (size_t)n + 1, fmt, ap);
    va_end(ap);
    b->n += (size_t)n;
}

const char *sb_str(Sb *b) {
    sb_reserve(b, 1);
    if (b->n == 0)
        b->p[0] = 0;
    return b->p;
}

size_t sb_len(const Sb *b) {
    return b->n;
}

void sb_clear(Sb *b) {
    b->n = 0;
    if (b->p)
        b->p[0] = 0;
}

void sb_free(Sb *b) {
    free(b->p);
    b->p = NULL;
    b->n = b->cap = 0;
}
