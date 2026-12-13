#include <stdlib.h>
#include "base.h"

static void *chk(void *p) {
    if (!p) {
        fputs("out of memory\n", stderr);
        abort();
    }
    return p;
}

void *xmalloc(size_t n) {
    return chk(malloc(n ? n : 1));
}

void *xcalloc(size_t k, size_t n) {
    if (!k || !n) {
        k = 1;
        n = 1;
    }
    return chk(calloc(k, n));
}

void *xrealloc(void *p, size_t n) {
    return chk(realloc(p, n ? n : 1));
}

void base_alloc_too_large(const char *what) {
    fprintf(stderr, "%s: allocation size overflow\n", what ? what : "allocation");
    abort();
}

static void chk_n(size_t n, size_t esz, const char *what) {
    if (esz && n > SIZE_MAX / esz)
        base_alloc_too_large(what);
}

void *base_calloc_n(size_t n, size_t esz, const char *what) {
    chk_n(n, esz, what);
    return xcalloc(n ? n : 1, esz ? esz : 1);
}

void *base_realloc_n(void *p, size_t n, size_t esz, const char *what) {
    chk_n(n, esz, what);
    return xrealloc(p, n * esz);
}

size_t base_cap_grow(size_t cur, size_t need, size_t esz, const char *what) {
    size_t c = cur ? cur : 8;

    if (!esz)
        esz = 1;
    chk_n(need, esz, what);
    while (c < need) {
        if (c > SIZE_MAX / 2) {
            c = need;             /* doubling would wrap: take need itself */
            break;
        }
        c *= 2;
    }
    chk_n(c, esz, what);
    return c;
}
