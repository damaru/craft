#ifndef SC_BASE_BASE_H
#define SC_BASE_BASE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

void *xmalloc(size_t n);
void *xcalloc(size_t k, size_t n);
void *xrealloc(void *p, size_t n);

#endif
