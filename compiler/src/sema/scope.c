#include "scope.h"

#include <string.h>

#include "sema.h"

HirScope *scope_new(Sema *s, HirScope *parent, int kind) {
    HirScope *sc = arena_alloc(s->arena, sizeof *sc);

    sc->parent = parent;
    sc->kind = kind;
    sc->arena = s->arena;
    sc->unit = parent ? parent->unit : NULL;
    sc->fn_ast = NULL;
    return sc;
}

/* A law and its proof def are one entity and share one name (rules.md B.2,
   C.1); nothing else may share a name.  The two declarations coexist in one
   scope, so a duplicate declaration may pair only a DK_LAW with a DK_CTFN. */
static bool law_pair(const HirDef *a, const HirDef *b) {
    return (a->kind == DK_LAW && b->kind == DK_CTFN) ||
           (a->kind == DK_CTFN && b->kind == DK_LAW);
}

enum { SCOPE_HASH_THRESHOLD = 16 };

static uint32_t sym_hash(Sym name) {
    uint32_t x = (uint32_t)name;

    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static void scope_rehash(HirScope *sc, uint32_t ncap) {
    uint32_t *idx = arena_alloc(sc->arena, (size_t)ncap * sizeof *idx);
    uint32_t mask = ncap - 1;

    memset(idx, 0, (size_t)ncap * sizeof *idx);
    for (uint32_t i = 0; i < sc->n; i++) {
        uint32_t slot = sym_hash(sc->v[i]->name) & mask;

        while (idx[slot])
            slot = (slot + 1) & mask;
        idx[slot] = i + 1;
    }
    sc->idx = idx;
    sc->idx_cap = ncap;
}

static void scope_idx_insert(HirScope *sc, uint32_t pos_in_v) {
    uint32_t mask, slot;

    if (!sc->idx_cap) {
        if (sc->n < SCOPE_HASH_THRESHOLD)
            return;
        scope_rehash(sc, 64);
        return;
    }
    if ((sc->n + 1) * 2 > sc->idx_cap) {
        scope_rehash(sc, sc->idx_cap * 2);
        return;
    }
    mask = sc->idx_cap - 1;
    slot = sym_hash(sc->v[pos_in_v]->name) & mask;
    while (sc->idx[slot])
        slot = (slot + 1) & mask;
    sc->idx[slot] = pos_in_v + 1;
}

HirDef *scope_declare(HirScope *sc, HirDef *d) {
    if (sc->idx_cap) {
        uint32_t mask = sc->idx_cap - 1;
        uint32_t slot = sym_hash(d->name) & mask;

        while (sc->idx[slot]) {
            HirDef *it = sc->v[sc->idx[slot] - 1];

            if (it->name == d->name && it->hyg == d->hyg) {
                if (it->ast && d->ast && it->ast == d->ast)
                    return it;      /* pass-0 placeholder for this very item */
                if (!law_pair(it, d))
                    return it;
            }
            slot = (slot + 1) & mask;
        }
    } else {
        for (uint32_t i = 0; i < sc->n; i++) {
            HirDef *it = sc->v[i];

            if (it->name != d->name || it->hyg != d->hyg)
                continue;
            if (it->ast && d->ast && it->ast == d->ast)
                return it;          /* pass-0 placeholder for this very item */
            if (law_pair(it, d))
                continue;           /* the law and its proof def share the name */
            return it;
        }
    }
    if (sc->n == sc->cap) {
        uint32_t cap = sc->cap ? sc->cap * 2 : 8;
        HirDef **v = arena_alloc(sc->arena, cap * sizeof *v);

        if (sc->n)
            memcpy(v, sc->v, sc->n * sizeof *v);
        sc->v = v;
        sc->cap = cap;
    }
    sc->v[sc->n] = d;     /* d->seq is assigned by pass 0 in unit source order */
    sc->n++;
    if (sc->idx_cap) {
        /* Insert the just-appended entry (rehash if load factor > 0.5). */
        if (sc->n * 2 > sc->idx_cap) {
            scope_rehash(sc, sc->idx_cap * 2);
        } else {
            uint32_t mask = sc->idx_cap - 1;
            uint32_t slot = sym_hash(d->name) & mask;

            while (sc->idx[slot])
                slot = (slot + 1) & mask;
            sc->idx[slot] = sc->n;
        }
    } else {
        scope_idx_insert(sc, sc->n - 1);
    }
    return NULL;
}

static bool visible(const HirDef *d, uint32_t hyg, uint32_t seq_limit) {
    if (seq_limit != UINT32_MAX && d->seq >= seq_limit)
        return false;
    /* Q152: a def is visible only to a use written in the same hygiene
     * context.  Two expansions of one macro cannot see each other's names
     * (which is what stops their binders from colliding), and ordinary source
     * cannot capture the names an expansion introduced.
     *
     * A use with no stamp is call-site source (ordinary code, or a `$x`
     * splice, whose meaning is the caller's): it must not see an expansion's
     * private names, or a splice inside a quote's own block would be captured
     * by the block's `const` of the same spelling.  A stamped use looks at
     * its own binders and then at its definition site (hyg_lookup_use), and
     * this chain is the last resort for a name the definition site lacks. */
    return d->hyg == hyg;
}

HirDef *scope_lookup(const HirScope *sc, Sym name, uint32_t hyg, uint32_t seq_limit) {
    for (; sc; sc = sc->parent) {
        const HirDef *law = NULL;

        if (sc->idx_cap) {
            uint32_t mask = sc->idx_cap - 1;
            uint32_t slot = sym_hash(name) & mask;

            while (sc->idx[slot]) {
                HirDef *d = sc->v[sc->idx[slot] - 1];

                if (d->name == name && visible(d, hyg, seq_limit)) {
                    if (d->kind != DK_LAW)
                        return d;
                    if (!law)
                        law = d;
                }
                slot = (slot + 1) & mask;
            }
        } else {
            for (uint32_t i = 0; i < sc->n; i++) {
                HirDef *d = sc->v[i];

                if (d->name != name || !visible(d, hyg, seq_limit))
                    continue;
                /* A name shared by a law and its proof def resolves to the proof
                   def in an expression (the recursive call in the body, for one);
                   the law is the fallback. */
                if (d->kind != DK_LAW)
                    return d;
                if (!law)
                    law = d;
            }
        }
        if (law)
            return (HirDef *)law;
    }
    return NULL;
}

HirDef *scope_member(const HirScope *members, Sym name) {
    if (!members)
        return NULL;
    if (members->idx_cap) {
        uint32_t mask = members->idx_cap - 1;
        uint32_t slot = sym_hash(name) & mask;

        while (members->idx[slot]) {
            HirDef *d = members->v[members->idx[slot] - 1];

            if (d->name == name)
                return d;
            slot = (slot + 1) & mask;
        }
        return NULL;
    }
    for (uint32_t i = 0; i < members->n; i++)
        if (members->v[i]->name == name)
            return members->v[i];
    return NULL;
}
