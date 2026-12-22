#ifndef SC_DYN_PRIV_H
#define SC_DYN_PRIV_H

#include <stdint.h>
#include <stddef.h>

#include "craft_dyn.h"
#include "craft_gc.h"
#include "craft_trap.h"

struct sc_dyn_list {
    sc_dyn *data;
    size_t len;
    size_t cap;
};

typedef struct ScMapEntry {
    const char *key;
    size_t klen;
    uint64_t hash;
    sc_dyn val;
} ScMapEntry;

struct sc_dyn_map {
    ScMapEntry *entries;
    size_t len;
    size_t cap;
    /* Open-addressed index table: 0 = empty, (idx + 1) = live entry index,
     * SIZE_MAX = tombstone. */
    size_t *slots;
    size_t slot_cap;
    size_t slot_used;
};

struct sc_dyn_fn {
    sc_dyn_fn_ptr fn;
    void *env;
    const char *name;
};

struct sc_dyn_host {
    void *ptr;
    const char *type_name;
    void (*finalizer)(void *);
    const void *vt;
};

typedef struct ScVmEntry {
    const char *name;
    sc_dyn_fn_ptr fn;
    void *env;
} ScVmEntry;

struct sc_vm {
    ScVmEntry *fns;
    size_t n;
    size_t cap;
};

static inline uint64_t scd_hash_bytes(const char *s, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (unsigned char)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

void scd_trap_msg(const char *msg);
void scd_trap_tag(const char *expected, uint32_t found);
void scd_trap_binop(const char *op, uint32_t ta, uint32_t tb);

#endif
