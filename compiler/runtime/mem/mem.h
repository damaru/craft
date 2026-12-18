#ifndef SC_MEM_H
#define SC_MEM_H

#include <stddef.h>

/* Tests rename the four functions by predefining SC_MEMFN(name). */
#ifndef SC_MEMFN
#define SC_MEMFN(name) name
#endif

void *SC_MEMFN(memcpy)(void *dst, const void *src, size_t n);
void *SC_MEMFN(memmove)(void *dst, const void *src, size_t n);
void *SC_MEMFN(memset)(void *dst, int c, size_t n);
int SC_MEMFN(memcmp)(const void *a, const void *b, size_t n);

#endif
