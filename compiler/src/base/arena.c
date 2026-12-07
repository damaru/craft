#include "arena.h"
#include <stdlib.h>
#include <string.h>

#define BLK_CAP 65536
#define HDR (((sizeof(Blk)) + 15) & ~(size_t)15)

typedef struct Blk Blk;

struct Blk {
    Blk *next;
    size_t cap, used;
};

struct Arena {
    Blk *head;
    size_t total;
};

static unsigned char *blk_data(Blk *b) {
    return (unsigned char *)b + HDR;
}

static void oom(void) {
    fputs("out of memory\n", stderr);
    abort();
}

static Blk *blk_new(Arena *a, size_t cap) {
    Blk *b = xmalloc(HDR + cap);
    b->cap = cap;
    b->used = 0;
    if (a->head && cap > BLK_CAP) {
        b->next = a->head->next;
        a->head->next = b;
    } else {
        b->next = a->head;
        a->head = b;
    }
    return b;
}

Arena *arena_new(void) {
    Arena *a = xcalloc(1, sizeof *a);
    return a;
}

void *arena_alloc(Arena *a, size_t n) {
    if (n > SIZE_MAX - 2 * HDR)
        oom();
    size_t r = n ? (n + 15) & ~(size_t)15 : 16;
    Blk *b = a->head;
    if (!b || b->cap - b->used < r)
        b = blk_new(a, r > BLK_CAP ? r : BLK_CAP);
    void *p = blk_data(b) + b->used;
    b->used += r;
    a->total += r;
    memset(p, 0, r);
    return p;
}

char *arena_strndup(Arena *a, const char *s, size_t n) {
    if (n == SIZE_MAX)
        oom();
    char *p = arena_alloc(a, n + 1);
    if (n)
        memcpy(p, s, n);
    p[n] = 0;
    return p;
}

size_t arena_used(const Arena *a) {
    return a->total;
}

void arena_free(Arena *a) {
    if (!a)
        return;
    for (Blk *b = a->head, *nx; b; b = nx) {
        nx = b->next;
        free(b);
    }
    free(a);
}
