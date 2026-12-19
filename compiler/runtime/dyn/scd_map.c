#include "dyn_priv.h"

#include <string.h>

#define SC_MAP_TOMB ((size_t)-1)

sc_dyn sc_dyn_map_new(void) {
    sc_dyn_map_t *m = (sc_dyn_map_t *)sc_gc_alloc(sizeof *m);
    sc_dyn d;

    memset(m, 0, sizeof *m);
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_MAP;
    d.v.p = m;
    return d;
}

static void map_rehash(sc_dyn_map_t *m, size_t ncap) {
    size_t *slots = (size_t *)sc_gc_alloc(ncap * sizeof(size_t));
    size_t mask = ncap - 1u;
    size_t i;

    memset(slots, 0, ncap * sizeof(size_t));
    for (i = 0; i < m->len; i++) {
        size_t s = (size_t)m->entries[i].hash & mask;
        while (slots[s] != 0)
            s = (s + 1u) & mask;
        slots[s] = i + 1u;
    }
    m->slots = slots;
    m->slot_cap = ncap;
    m->slot_used = m->len;
}

static size_t map_find_slot(const sc_dyn_map_t *m, const char *k, size_t klen, uint64_t h) {
    size_t mask, s;

    if (!m || m->slot_cap == 0)
        return SC_MAP_TOMB;
    mask = m->slot_cap - 1u;
    s = (size_t)h & mask;
    for (;;) {
        size_t v = m->slots[s];
        if (v == 0)
            return SC_MAP_TOMB;
        if (v != SC_MAP_TOMB) {
            const ScMapEntry *e = &m->entries[v - 1u];
            if (e->hash == h && e->klen == klen && (klen == 0 || memcmp(e->key, k, klen) == 0))
                return s;
        }
        s = (s + 1u) & mask;
    }
}

size_t sc_dyn_map_len(const sc_dyn_map_t *m) {
    return m ? m->len : 0u;
}

int sc_dyn_map_has(const sc_dyn_map_t *m, const char *k, size_t klen) {
    uint64_t h = scd_hash_bytes(k ? k : "", klen);
    return map_find_slot(m, k ? k : "", klen, h) != SC_MAP_TOMB;
}

int sc_dyn_map_at(const sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn *out) {
    uint64_t h = scd_hash_bytes(k ? k : "", klen);
    size_t s = map_find_slot(m, k ? k : "", klen, h);
    if (s == SC_MAP_TOMB)
        return 0;
    if (out)
        *out = m->entries[m->slots[s] - 1u].val;
    return 1;
}

sc_dyn sc_dyn_map_get(const sc_dyn_map_t *m, const char *k, size_t klen) {
    sc_dyn v;
    if (!sc_dyn_map_at(m, k, klen, &v))
        sc_trap("dyn", 0, 0, SC_TRAP_KEY_ABSENT);
    return v;
}

void sc_dyn_map_set_str(sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn val) {
    uint64_t h = scd_hash_bytes(k ? k : "", klen);
    size_t s = map_find_slot(m, k ? k : "", klen, h);
    char *kcopy;
    size_t mask;

    if (s != SC_MAP_TOMB) {
        m->entries[m->slots[s] - 1u].val = val;
        return;
    }

    if (m->len == m->cap) {
        size_t ncap = m->cap ? m->cap * 2u : 8u;
        ScMapEntry *ne = (ScMapEntry *)sc_gc_alloc(ncap * sizeof(ScMapEntry));
        if (m->len > 0 && m->entries)
            memcpy(ne, m->entries, m->len * sizeof(ScMapEntry));
        m->entries = ne;
        m->cap = ncap;
    }
    if (m->slot_cap == 0 || (m->slot_used + 1u) * 10u >= m->slot_cap * 7u)
        map_rehash(m, m->slot_cap ? m->slot_cap * 2u : 16u);

    kcopy = (char *)sc_gc_alloc(klen + 1u);
    if (klen > 0 && k)
        memcpy(kcopy, k, klen);
    kcopy[klen] = '\0';

    m->entries[m->len].key = kcopy;
    m->entries[m->len].klen = klen;
    m->entries[m->len].hash = h;
    m->entries[m->len].val = val;
    m->len++;

    mask = m->slot_cap - 1u;
    s = (size_t)h & mask;
    while (m->slots[s] != 0 && m->slots[s] != SC_MAP_TOMB)
        s = (s + 1u) & mask;
    if (m->slots[s] == 0)
        m->slot_used++;
    m->slots[s] = m->len; /* (m->len - 1) + 1 */
}

void sc_dyn_map_set(sc_dyn_map_t *m, sc_dyn key, sc_dyn val) {
    size_t klen = 0;
    const char *ks = sc_dyn_as_str(key, &klen);
    sc_dyn_map_set_str(m, ks, klen, val);
}

int sc_dyn_map_remove(sc_dyn_map_t *m, const char *k, size_t klen, sc_dyn *out) {
    uint64_t h = scd_hash_bytes(k ? k : "", klen);
    size_t s = map_find_slot(m, k ? k : "", klen, h);
    size_t idx;

    if (s == SC_MAP_TOMB)
        return 0;
    idx = m->slots[s] - 1u;
    if (out)
        *out = m->entries[idx].val;
    if (idx + 1u < m->len)
        memmove(&m->entries[idx], &m->entries[idx + 1u], (m->len - idx - 1u) * sizeof(ScMapEntry));
    m->len--;
    /* Re-index slots cleanly so insertion order and indices stay exact. */
    map_rehash(m, m->slot_cap);
    return 1;
}

sc_dyn sc_dyn_map_keys(const sc_dyn_map_t *m) {
    sc_dyn l = sc_dyn_list_new();
    sc_dyn_list_t *lp = sc_dyn_as_list(l);
    size_t i;

    for (i = 0; m && i < m->len; i++)
        sc_dyn_list_push(lp, sc_dyn_str_static(m->entries[i].key, m->entries[i].klen));
    return l;
}

void sc_dyn_map_entry_at(const sc_dyn_map_t *m, size_t idx,
                      const char **out_k, size_t *out_klen, sc_dyn *out_v) {
    if (!m || idx >= m->len)
        sc_trap_bounds("dyn", 0, 0, sc_val_u((uint64_t)idx), (uint64_t)(m ? m->len : 0u));
    if (out_k)    *out_k    = m->entries[idx].key;
    if (out_klen) *out_klen = m->entries[idx].klen;
    if (out_v)    *out_v    = m->entries[idx].val;
}
