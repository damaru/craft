#include <string.h>

#include "sema/reqs.h"

#include "hash.h"
#include "map.h"

/* generics A12: the instantiation table (Requirement 18).

   Interned by definition, the *erased* type arguments (the `shape` pointer, so
   two calls that differ only in a lifetime are one instantiation) and the const
   argument terms (so two calls that differ only in `const n` are two
   instantiations). The first request keeps its position, its first use and its
   unit; a second returns the same entry. lower reads this table and emits the
   instances; generics emits nothing. */

typedef struct InstKey {
    Decl def;
    const Type *const *targs; uint32_t ntargs;
    const ConstTerm *const *cargs; uint32_t ncargs;
} InstKey;

struct InstTable {
    GenCtx *g;
    Inst **insts; uint32_t n, cap;      /* by id - 1 */
    Map *bykey;                         /* InstKey* -> Inst* */
};

static uint64_t ikey_hash(const void *p) {
    const InstKey *k = p;
    uint64_t h = hash_u64((uint64_t)(uintptr_t)k->def);
    uint32_t i;

    h = hash_combine(h, hash_u64(k->ntargs));
    for (i = 0; i < k->ntargs; i++)
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)k->targs[i]));
    h = hash_combine(h, hash_u64(k->ncargs));
    for (i = 0; i < k->ncargs; i++)
        h = hash_combine(h, hash_u64((uint64_t)(uintptr_t)k->cargs[i]));
    return h;
}

static bool ikey_eq(const void *a, const void *b) {
    const InstKey *x = a, *y = b;
    uint32_t i;

    if (x->def != y->def || x->ntargs != y->ntargs || x->ncargs != y->ncargs)
        return false;
    for (i = 0; i < x->ntargs; i++)
        if (x->targs[i] != y->targs[i])
            return false;
    for (i = 0; i < x->ncargs; i++)
        if (x->cargs[i] != y->cargs[i])
            return false;
    return true;
}

static void insts_ensure(GenCtx *g) {
    if (g->insts)
        return;
    g->insts = arena_alloc(g->ar, sizeof *g->insts);
    g->insts->g = g;
    g->insts->bykey = map_new(ikey_hash, ikey_eq);
}

Inst *inst_intern(GenCtx *g, Decl def, const Type *const *targs, uint32_t n,
                  const ConstTerm *const *cargs, uint32_t nc, Pos at, Unit unit) {
    InstKey *key;
    Inst *hit, *inst;
    uint32_t i;

    insts_ensure(g);
    key = arena_alloc(g->ar, sizeof *key);
    key->def = def;
    key->ntargs = n;
    key->ncargs = nc;
    if (n) {
        const Type **erased = arena_alloc(g->ar, (size_t)n * sizeof *erased);

        for (i = 0; i < n; i++)
            erased[i] = targs[i] ? targs[i]->shape : NULL;
        key->targs = erased;
    }
    if (nc) {
        const ConstTerm **cts = arena_alloc(g->ar, (size_t)nc * sizeof *cts);

        for (i = 0; i < nc; i++)
            cts[i] = cargs[i];
        key->cargs = cts;
    }

    hit = map_get(g->insts->bykey, key);
    if (hit)
        return hit;

    inst = arena_alloc(g->ar, sizeof *inst);
    inst->id = g->insts->n + 1;
    inst->def = def;
    inst->targs = key->targs;
    inst->ntargs = n;
    inst->cargs = key->cargs;
    inst->ncargs = nc;
    inst->first_use = at;
    inst->unit = unit;

    if (g->insts->n == g->insts->cap) {
        uint32_t cap = g->insts->cap ? g->insts->cap * 2u : 8u;
        Inst **nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (g->insts->n)
            memcpy(nv, g->insts->insts, (size_t)g->insts->n * sizeof *nv);
        g->insts->insts = nv;
        g->insts->cap = cap;
    }
    g->insts->insts[g->insts->n++] = inst;
    map_put(g->insts->bykey, key, inst);
    return inst;
}

void insts_free(InstTable *t) {
    if (!t)
        return;
    map_free(t->bykey);
    t->bykey = NULL;
}

uint32_t inst_count(const GenCtx *g) {
    return g->insts ? g->insts->n : 0;
}

const Inst *inst_get(const GenCtx *g, uint32_t id) {
    if (!g->insts || id == 0 || id > g->insts->n)
        return NULL;
    return g->insts->insts[id - 1];
}
