#include "hyg.h"

#include "sema/sema.h"

const HygEntry *hyg_get(const Sema *s, HygId id) {
    if (id == 0 || id > s->nhyg)
        return NULL;
    return &s->hyg[id - 1];
}

HygId hyg_of(Sema *s, const Node *n) {
    OriginId org;

    if (!n)
        return 0;
    org = n->org;
    while (org) {
        const struct HygEntry *e = hyg_get(s, org);
        const Origin *o;
        Pos p = node_pos(n);

        if (!e)
            break;
        if (p.file == e->root_pos.file && p.off >= e->root_pos.off)
            return org;
        o = s->ast ? ast_origin(s->ast, org) : NULL;
        org = o ? o->parent : 0;
    }
    return 0;
}
