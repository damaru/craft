#ifndef SC_BASE_BASE_H
#define SC_BASE_BASE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

void *xmalloc(size_t n);
void *xcalloc(size_t k, size_t n);
void *xrealloc(void *p, size_t n);

/* Allocation arithmetic that reports instead of wrapping.  A container that
 * grows must not compute an element count, a byte count or a capacity that
 * wraps around SIZE_MAX: the wrapped value is small, the allocation succeeds,
 * and the write that follows is out of bounds.  These helpers compute the same
 * numbers with the wrap checked; a request that cannot be represented prints
 * "<what>: allocation size overflow" on stderr and aborts, like the
 * out-of-memory path of xmalloc. */
void base_alloc_too_large(const char *what);                     /* does not return */
void *base_calloc_n(size_t n, size_t esz, const char *what);      /* zeroed */
void *base_realloc_n(void *p, size_t n, size_t esz, const char *what);
/* The capacity to grow to: the smallest power-of-two capacity >= need, grown
 * from cur (8 when cur is 0), such that cap * esz cannot wrap. */
size_t base_cap_grow(size_t cur, size_t need, size_t esz, const char *what);

#endif
