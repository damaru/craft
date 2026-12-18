#include "mem.h"

void *SC_MEMFN(memset)(void *dst, int c, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    unsigned char v = (unsigned char)c;
    size_t i;

    for (i = 0; i < n; i++)
        d[i] = v;
    return dst;
}
