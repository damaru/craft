#include "hyg.h"

#include <string.h>

#include "sema/sema.h"

HygId hyg_new(Sema *s, OriginId org, HirDef *macro, HirScope *defscope, Pos root_pos) {
    if (s->nhyg == s->caphyg) {
        uint32_t cap = s->caphyg ? s->caphyg * 2 : 16;
        struct HygEntry *v = xrealloc(s->hyg, cap * sizeof *v);

        s->hyg = v;
        s->caphyg = cap;
    }
    s->hyg[s->nhyg].org = org;
    s->hyg[s->nhyg].macro = macro;
    s->hyg[s->nhyg].defscope = defscope;
    s->hyg[s->nhyg].root_pos = root_pos;
    s->hyg[s->nhyg].serial = s->nhyg + 1;
    return ++s->nhyg;
}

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
