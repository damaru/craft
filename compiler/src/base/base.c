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
