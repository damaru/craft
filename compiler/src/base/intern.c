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
    struct Interner *next;
};

/* Live interners, newest first; intern_str_any searches this list. */
static Interner *g_live;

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
    in->next = g_live;
    g_live = in;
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

/* Both halves of the table index are uint32_t (Sym and Ent.len), so a name of
   more than UINT32_MAX bytes and a symbol number past UINT32_MAX are both
   unrepresentable.  Neither is reachable from a source file that exists, but
   truncating rather than reporting would be silent: (uint32_t)n stores a
   length that never compares equal again, and in->n past UINT32_MAX wraps the
   Sym to 0, which means "no symbol", so the next name reuses a live symbol and
   name resolution answers with the wrong name.  Report both. */
static void intern_put(Interner *in, uint32_t h, const char *s, size_t n) {
    if (in->n > UINT32_MAX) {
        fputs("intern: symbol space exhausted (more than UINT32_MAX names)\n", stderr);
        abort();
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
    in->n++;
}

Sym intern(Interner *in, const char *s, size_t n) {
    uint32_t h;
    uint32_t mask;

    /* Checked before the bytes are touched: fnv1a would read n bytes from a
       buffer that cannot be that long. */
    if (n > UINT32_MAX) {
        fputs("intern: name longer than UINT32_MAX bytes\n", stderr);
        abort();
    }
    h = fnv1a(s, n);
    mask = in->tcap - 1;
    for (uint32_t i = h & mask; in->tab[i]; i = (i + 1) & mask) {
        const Ent *e = &in->ents[in->tab[i]];
        if (e->hash == h && e->len == n && (n == 0 || memcmp(e->p, s, n) == 0))
            return in->tab[i];
    }
    intern_put(in, h, s, n);
    return (Sym)(in->n - 1);
}

const char *intern_str(const Interner *in, Sym s, size_t *len) {
    if (s == 0 || s >= in->n)
        return NULL;
    if (len)
        *len = in->ents[s].len;
    return in->ents[s].p;
}

const char *intern_str_any(Sym s) {
    if (s == 0)
        return NULL;
    for (const Interner *in = g_live; in; in = in->next)
        if (s < in->n)
            return in->ents[s].p;
    return NULL;
}

size_t intern_count(const Interner *in) {
    return in->n - 1;
}

void intern_free(Interner *in) {
    if (!in)
        return;
    if (g_live == in) {
        g_live = in->next;
    } else {
        for (Interner *p = g_live; p; p = p->next) {
            if (p->next == in) {
                p->next = in->next;
                break;
            }
        }
    }
    free(in->tab);
    free(in->ents);
    arena_free(in->a);
    free(in);
}
