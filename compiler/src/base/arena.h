#ifndef SC_BASE_ARENA_H
#define SC_BASE_ARENA_H

#include "base.h"

typedef struct Arena Arena;

Arena *arena_new(void);                                   /* default block 64 KiB */
void *arena_alloc(Arena *a, size_t n);                    /* zeroed, 16-aligned */
char *arena_strndup(Arena *a, const char *s, size_t n);   /* copies n bytes + NUL */
size_t arena_used(const Arena *a);                        /* bytes handed out */
void arena_free(Arena *a);

#endif
