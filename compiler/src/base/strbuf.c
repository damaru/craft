#include "strbuf.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* b->n + n + 1 is the buffer size a write of n bytes at the end needs.  It is
   checked here because the sum itself can wrap, and a wrapped need reserves a
   small buffer for a large memcpy. */
static size_t sb_need(const Sb *b, size_t n, const char *what) {
    if (b->n >= SIZE_MAX || n > SIZE_MAX - b->n - 1)
        base_alloc_too_large(what);
    return b->n + n + 1;
}

static void sb_reserve(Sb *b, size_t need) {
    if (need > b->cap) {
        size_t c = base_cap_grow(b->cap ? b->cap : 16, need, 1, "strbuf");
        b->p = base_realloc_n(b->p, c, 1, "strbuf");
        b->cap = c;
    }
}

void sb_init(Sb *b) {
    b->p = NULL;
    b->n = b->cap = 0;
}

void sb_putc(Sb *b, char c) {
    sb_reserve(b, sb_need(b, 1, "strbuf"));
    b->p[b->n++] = c;
    b->p[b->n] = 0;
}

/* Contract: a zero-length write copies nothing and leaves the buffer
   NUL-terminated whatever s is, because callers legitimately pass an empty
   slice whose pointer is NULL.  memcpy(dst, NULL, 0) is still undefined (C11
   7.24.1p2: both pointers must be valid) and is a hard
   -fsanitize=undefined failure, so the copy is skipped.  A NULL source with a
   non-zero length is a caller bug and is reported rather than left to fault
   inside memcpy. */
void sb_putn(Sb *b, const char *s, size_t n) {
    if (n == 0) {
        sb_reserve(b, sb_need(b, 0, "strbuf"));
        b->p[b->n] = 0;
        return;
    }
    if (!s) {
        fputs("strbuf: NULL source with a non-zero length\n", stderr);
        abort();
    }
    sb_reserve(b, sb_need(b, n, "strbuf"));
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
    sb_reserve(b, sb_need(b, (size_t)n, "strbuf"));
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
