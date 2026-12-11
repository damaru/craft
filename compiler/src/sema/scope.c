#include "scope.h"

#include <string.h>

#include "sema.h"

HirScope *scope_new(Sema *s, HirScope *parent, int kind) {
    HirScope *sc = arena_alloc(s->arena, sizeof *sc);

    sc->parent = parent;
    sc->kind = kind;
    sc->arena = s->arena;
    sc->unit = parent ? parent->unit : NULL;
    return sc;
}

HirDef *scope_declare(HirScope *sc, HirDef *d) {
    for (uint32_t i = 0; i < sc->n; i++) {
        HirDef *it = sc->v[i];

        if (it->name == d->name && it->hyg == d->hyg)
            return it;
    }
    if (sc->n == sc->cap) {
        uint32_t cap = sc->cap ? sc->cap * 2 : 8;
        HirDef **v = arena_alloc(sc->arena, cap * sizeof *v);

        if (sc->n)
            memcpy(v, sc->v, sc->n * sizeof *v);
        sc->v = v;
        sc->cap = cap;
    }
    sc->v[sc->n++] = d;   /* d->seq is assigned by pass 0 in unit source order */
    return NULL;
}

static bool visible(const HirDef *d, uint32_t hyg, uint32_t seq_limit) {
    if (seq_limit != UINT32_MAX && d->seq >= seq_limit)
        return false;
    /* Q152: a def introduced by an expansion (hyg != 0) is visible to uses of
     * that same expansion, and to any use written outside expanded code
     * (hyg == 0).  Defs from ordinary source are visible to everyone.  A use
     * inside one expansion therefore cannot see a *different* expansion's
     * names, which is what stops two splices of the same macro from colliding. */
    if (hyg == 0)
        return true;
    return d->hyg == hyg || d->hyg == 0;
}

HirDef *scope_lookup(const HirScope *sc, Sym name, uint32_t hyg, uint32_t seq_limit) {
    for (; sc; sc = sc->parent) {
        for (uint32_t i = 0; i < sc->n; i++) {
            HirDef *d = sc->v[i];

            if (d->name == name && visible(d, hyg, seq_limit))
                return d;
        }
    }
    return NULL;
}

HirDef *scope_member(const HirScope *members, Sym name) {
    if (!members)
        return NULL;
    for (uint32_t i = 0; i < members->n; i++)
        if (members->v[i]->name == name)
            return members->v[i];
    return NULL;
}
