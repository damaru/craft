#include "dyn_priv.h"

#include <string.h>

sc_dyn sc_dyn_list_new(void) {
    sc_dyn_list_t *l = (sc_dyn_list_t *)sc_gc_alloc(sizeof *l);
    sc_dyn d;

    l->data = NULL;
    l->len = 0;
    l->cap = 0;
    memset(&d, 0, sizeof d);
    d.tag = SC_DYN_LIST;
    d.v.p = l;
    return d;
}

static void list_grow(sc_dyn_list_t *l, size_t need) {
    size_t ncap = l->cap ? l->cap : 8u;
    sc_dyn *nd;

    while (ncap < need)
        ncap *= 2u;
    nd = (sc_dyn *)sc_gc_alloc(ncap * sizeof(sc_dyn));
    if (l->len > 0 && l->data)
        memcpy(nd, l->data, l->len * sizeof(sc_dyn));
    l->data = nd;
    l->cap = ncap;
}

size_t sc_dyn_list_len(const sc_dyn_list_t *l) {
    return l ? l->len : 0u;
}

sc_dyn sc_dyn_list_get(const sc_dyn_list_t *l, size_t idx) {
    if (!l || idx >= l->len)
        sc_trap_bounds("dyn", 0, 0, sc_val_u((uint64_t)idx), (uint64_t)(l ? l->len : 0u));
    return l->data[idx];
}

int sc_dyn_list_at(const sc_dyn_list_t *l, size_t idx, sc_dyn *out) {
    if (!l || idx >= l->len)
        return 0;
    if (out)
        *out = l->data[idx];
    return 1;
}

void sc_dyn_list_set(sc_dyn_list_t *l, size_t idx, sc_dyn val) {
    if (!l || idx >= l->len)
        sc_trap_bounds("dyn", 0, 0, sc_val_u((uint64_t)idx), (uint64_t)(l ? l->len : 0u));
    l->data[idx] = val;
}

void sc_dyn_list_push(sc_dyn_list_t *l, sc_dyn val) {
    if (l->len == l->cap)
        list_grow(l, l->len + 1u);
    l->data[l->len++] = val;
}

sc_dyn sc_dyn_list_pop(sc_dyn_list_t *l) {
    if (!l || l->len == 0)
        sc_trap_bounds("dyn", 0, 0, sc_val_u(0), 0);
    return l->data[--l->len];
}

void sc_dyn_list_insert_at(sc_dyn_list_t *l, size_t idx, sc_dyn val) {
    if (!l || idx > l->len)
        sc_trap_bounds("dyn", 0, 0, sc_val_u((uint64_t)idx), (uint64_t)(l ? l->len : 0u));
    if (l->len == l->cap)
        list_grow(l, l->len + 1u);
    if (idx < l->len)
        memmove(&l->data[idx + 1u], &l->data[idx], (l->len - idx) * sizeof(sc_dyn));
    l->data[idx] = val;
    l->len++;
}

sc_dyn sc_dyn_list_remove(sc_dyn_list_t *l, size_t idx) {
    sc_dyn v;
    if (!l || idx >= l->len)
        sc_trap_bounds("dyn", 0, 0, sc_val_u((uint64_t)idx), (uint64_t)(l ? l->len : 0u));
    v = l->data[idx];
    if (idx + 1u < l->len)
        memmove(&l->data[idx], &l->data[idx + 1u], (l->len - idx - 1u) * sizeof(sc_dyn));
    l->len--;
    return v;
}
