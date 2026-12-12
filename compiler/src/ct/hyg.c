#include "hyg.h"

#include "sema/sema.h"

const HygEntry *hyg_get(const Sema *s, HygId id) {
    if (id == 0 || id > s->nhyg)
        return NULL;
    return &s->hyg[id - 1];
}

/* The entry registered for an AST origin.  A quote instantiation creates the
 * origin and its hygiene entry together (expand_call.c), so the two counters
 * no longer have to agree by coincidence: this is the map from one to the
 * other.  Origin 0 is ordinary source and never carries a stamp. */
HygId hyg_of_origin(const Sema *s, OriginId org) {
    if (!org)
        return 0;
    for (uint32_t i = 0; i < s->nhyg; i++)
        if (s->hyg[i].org == org)
            return s->hyg[i].serial;
    return 0;
}

/* Q152: the stamp of a node, 0 for ordinary source.
 *
 * A node carries an origin when it was written inside a `quote { ... }`
 * template (`ast_splice_subst` stamps the clone with the expansion's origin)
 * or when it is a repeated `$x` (stamped with the same origin but keeping the
 * caller's span).  Only a node whose own span lies inside the origin's quote
 * span was written at the definition site; a spliced node keeps the position
 * where its tokens were written, so it stays outside and keeps the caller's
 * meaning.  That distinction used to be made by comparing against the call
 * position, which silently disabled hygiene for a macro defined above its
 * call in the same file. */
HygId hyg_of(Sema *s, const Node *n) {
    OriginId org;
    Pos p;

    if (!n)
        return 0;
    p = node_pos(n);
    org = n->org;
    while (org) {
        const Origin *o = s->ast ? ast_origin(s->ast, org) : NULL;
        HygId h = hyg_of_origin(s, org);

        if (h && o && p.file == o->quote.file &&
            p.off >= o->quote.lo && p.off <= o->quote.hi)
            return h;
        org = o ? o->parent : 0;
    }
    return 0;
}
