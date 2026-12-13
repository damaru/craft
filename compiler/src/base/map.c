#include "map.h"

#include <stdlib.h>
#include <string.h>

#include "hash.h"

typedef struct {
    const void *key;
    void *val;
    bool dead;
} Entry;

struct Map {
    MapHash hash;
    MapEq eq;
    Entry *e;
    size_t n, cap, live;
    size_t *idx;        /* entry numbers, IDX_EMPTY when free */
    size_t icap;
};

#define IDX_EMPTY ((size_t)-1)

static size_t find_slot(const Map *m, const void *key, uint64_t h,
                        bool *found, size_t *entry) {
    size_t mask = m->icap - 1;
    size_t i = (size_t)h & mask;

    for (;;) {
        size_t ei = m->idx[i];
        if (ei == IDX_EMPTY) {
            *found = false;
            return i;
        }
        if (m->eq(m->e[ei].key, key)) {
            *found = true;
            *entry = ei;
            return i;
        }
        i = (i + 1) & mask;
    }
}

static void map_rehash(Map *m, size_t need) {
    size_t j = 0;
    size_t want = need ? need : 1;
    size_t icap;

    for (size_t i = 0; i < m->n; i++)
        if (!m->e[i].dead)
            m->e[j++] = m->e[i];
    m->n = j;
    m->live = j;

    /* Slots for `want` live entries at the 3/4 load factor, plus the doubling
       to a power of two, with both steps checked: an unchecked slot count
       wraps to a small table that then indexes out of bounds. */
    if (want > SIZE_MAX / 4 * 3)
        base_alloc_too_large("map index");
    icap = base_cap_grow(8, want + (want + 2) / 3, sizeof *m->idx, "map index");
    free(m->idx);
    m->idx = base_calloc_n(icap, sizeof *m->idx, "map index");
    m->icap = icap;
    for (size_t i = 0; i < icap; i++)
        m->idx[i] = IDX_EMPTY;
    for (size_t i = 0; i < m->n; i++) {
        size_t s = (size_t)m->hash(m->e[i].key) & (icap - 1);
        while (m->idx[s] != IDX_EMPTY)
            s = (s + 1) & (icap - 1);
        m->idx[s] = i;
    }
}

Map *map_new(MapHash h, MapEq eq) {
    Map *m = xcalloc(1, sizeof *m);
    m->hash = h;
    m->eq = eq;
    return m;
}

static uint64_t ptr_hash(const void *k) {
    return hash_u64((uint64_t)(uintptr_t)k);
}

static bool ptr_eq(const void *a, const void *b) {
    return a == b;
}

static uint64_t str_hash(const void *k) {
    const char *s = k;
    return hash_bytes(s, strlen(s));
}

static bool str_eq(const void *a, const void *b) {
    return strcmp(a, b) == 0;
}

Map *map_new_ptr(void) {
    return map_new(ptr_hash, ptr_eq);
}

Map *map_new_str(void) {
    return map_new(str_hash, str_eq);
}

void *map_get(const Map *m, const void *key) {
    bool found;
    size_t ei = 0;

    if (!m->icap)
        return NULL;
    find_slot(m, key, m->hash(key), &found, &ei);
    return found ? m->e[ei].val : NULL;
}

bool map_has(const Map *m, const void *key) {
    bool found;
    size_t ei = 0;

    if (!m->icap)
        return false;
    find_slot(m, key, m->hash(key), &found, &ei);
    return found;
}

void map_put(Map *m, const void *key, void *val) {
    bool found;
    size_t ei = 0;
    uint64_t h;

    if (!m->icap || (m->n + 1) * 4 >= m->icap * 3)
        map_rehash(m, m->n + 1);
    h = m->hash(key);
    size_t s = find_slot(m, key, h, &found, &ei);
    if (found) {
        m->e[ei].val = val;
        return;
    }
    if (m->n == m->cap) {
        m->cap = base_cap_grow(m->cap, m->n + 1, sizeof *m->e, "map entry");
        m->e = base_realloc_n(m->e, m->cap, sizeof *m->e, "map entry");
    }
    m->e[m->n].key = key;
    m->e[m->n].val = val;
    m->e[m->n].dead = false;
    m->idx[s] = m->n;
    m->n++;
    m->live++;
}

bool map_del(Map *m, const void *key) {
    bool found;
    size_t ei = 0;
    size_t mask, i, j;

    if (!m->icap)
        return false;
    size_t s = find_slot(m, key, m->hash(key), &found, &ei);
    if (!found)
        return false;
    m->e[ei].dead = true;
    m->live--;

    mask = m->icap - 1;
    i = s;
    j = (i + 1) & mask;
    for (;;) {
        size_t ej = m->idx[j];
        size_t home;

        if (ej == IDX_EMPTY)
            break;
        home = (size_t)m->hash(m->e[ej].key) & mask;
        if (((j - home) & mask) >= ((j - i) & mask)) {
            m->idx[i] = ej;
            i = j;
        }
        j = (j + 1) & mask;
    }
    m->idx[i] = IDX_EMPTY;

    if (m->n > 32 && m->live * 4 < m->n)
        map_rehash(m, m->live);
    return true;
}

size_t map_count(const Map *m) {
    return m->live;
}

bool map_next(const Map *m, size_t *it, const void **key, void **val) {
    while (*it < m->n) {
        size_t i = (*it)++;
        if (m->e[i].dead)
            continue;
        if (key)
            *key = m->e[i].key;
        if (val)
            *val = m->e[i].val;
        return true;
    }
    return false;
}

void map_free(Map *m) {
    if (!m)
        return;
    free(m->e);
    free(m->idx);
    free(m);
}
