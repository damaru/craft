#include "intern.h"
#include "arena.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
    uint32_t len;
    uint32_t hash;
} Ent;

struct Interner {
    Arena *a;
    Ent *ents;
    size_t n, cap;
    uint32_t *tab;
    uint32_t tcap;
};

static uint32_t fnv1a(const char *s, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= 16777619u;
    }
    return h;
}

Interner *intern_new(void) {
    Interner *in = xcalloc(1, sizeof *in);
    in->a = arena_new();
    in->cap = 64;
    in->ents = xcalloc(in->cap, sizeof *in->ents);
    in->n = 1;
    in->tcap = 64;
    in->tab = xcalloc(in->tcap, sizeof *in->tab);
    return in;
}

static void tab_put(uint32_t *tab, uint32_t mask, uint32_t h, uint32_t sym) {
    uint32_t i = h & mask;
    while (tab[i])
        i = (i + 1) & mask;
    tab[i] = sym;
}

static void tab_grow(Interner *in) {
    uint32_t *nt;
    uint32_t ncap;

    if (in->tcap > UINT32_MAX / 2)
        base_alloc_too_large("intern table");   /* the slot count is uint32_t */
    ncap = in->tcap * 2;
    nt = base_calloc_n(ncap, sizeof *nt, "intern table");
    for (size_t s = 1; s < in->n; s++)
        tab_put(nt, ncap - 1, in->ents[s].hash, (uint32_t)s);
    free(in->tab);
    in->tab = nt;
    in->tcap = ncap;
}

Sym intern(Interner *in, const char *s, size_t n) {
    uint32_t h = fnv1a(s, n);
    uint32_t mask = in->tcap - 1;
    for (uint32_t i = h & mask; in->tab[i]; i = (i + 1) & mask) {
        const Ent *e = &in->ents[in->tab[i]];
        if (e->hash == h && e->len == n && (n == 0 || memcmp(e->p, s, n) == 0))
            return in->tab[i];
    }
    if (in->n * 4 > (size_t)in->tcap * 3)
        tab_grow(in);
    if (in->n == in->cap) {
        in->cap = base_cap_grow(in->cap, in->n + 1, sizeof *in->ents, "intern entry");
        in->ents = base_realloc_n(in->ents, in->cap, sizeof *in->ents, "intern entry");
    }
    Ent *e = &in->ents[in->n];
    e->p = arena_strndup(in->a, s, n);
    e->len = (uint32_t)n;
    e->hash = h;
    tab_put(in->tab, in->tcap - 1, h, (uint32_t)in->n);
    return (Sym)in->n++;
}

const char *intern_str(const Interner *in, Sym s, size_t *len) {
    if (s == 0 || s >= in->n)
        return NULL;
    if (len)
        *len = in->ents[s].len;
    return in->ents[s].p;
}

size_t intern_count(const Interner *in) {
    return in->n - 1;
}

void intern_free(Interner *in) {
    if (!in)
        return;
    free(in->tab);
    free(in->ents);
    arena_free(in->a);
    free(in);
}
