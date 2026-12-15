#include "hyg_stamp.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/scope.h"
#include "syntax/ast_priv.h"
#include "syntax/tok.h"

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

uint32_t hyg_key(Sema *s, const Node *n) {
    return n ? hyg_of(s, n) : 0;
}

HirDef *hyg_declare(Sema *s, HirScope *sc, HirDef *d, const Node *decl, bool item) {
    uint32_t h = hyg_key(s, decl);

    d->hyg = h;
    if (item && h)
        d->flags |= DF_HYGIENIC;
    return scope_declare(sc, d);
}

HirDef *hyg_lookup_binder(const HirScope *sc, Sym name, uint32_t hyg, uint32_t seq_limit) {
    for (; sc; sc = sc->parent) {
        for (uint32_t i = 0; i < sc->n; i++) {
            HirDef *d = sc->v[i];

            if (d->name == name && d->hyg == hyg &&
                (seq_limit == UINT32_MAX || d->seq < seq_limit))
                return d;
        }
    }
    return NULL;
}

static bool defsite_visible(const HirDef *d) {
    if (d->hyg != 0)
        return false;
    if ((d->flags & DF_HIDDEN) && d->state == DS_DECLARED)
        return false;               /* a private stub kept only for E204 */
    return true;
}

HirDef *hyg_lookup_defsite(Sema *s, uint32_t hyg, Sym name, uint32_t seq_limit) {
    const HygEntry *e = hyg_get(s, hyg);
    const HirScope *sc;

    if (!e || !e->defscope)
        return NULL;
    for (sc = e->defscope; sc; sc = sc->parent) {
        for (uint32_t i = 0; i < sc->n; i++) {
            HirDef *d = sc->v[i];

            if (d->name == name && defsite_visible(d) &&
                (seq_limit == UINT32_MAX || d->seq < seq_limit))
                return d;
        }
    }
    if (s->prelude)
        for (sc = s->prelude; sc; sc = sc->parent)
            for (uint32_t i = 0; i < sc->n; i++) {
                HirDef *d = sc->v[i];

                if (d->name == name && defsite_visible(d) &&
                    (seq_limit == UINT32_MAX || d->seq < seq_limit))
                    return d;
            }
    return NULL;
}

HirDef *hyg_resolve_ref(Sema *s, HirScope *sc, const Node *ref, uint32_t seq_limit) {
    uint32_t h;
    HirDef *d;

    if (!ref)
        return NULL;
    h = hyg_key(s, ref);
    d = hyg_lookup_binder(sc, ref->name, h, seq_limit);
    if (d || h == 0)
        return d;
    d = hyg_lookup_defsite(s, h, ref->name, seq_limit);
    if (!d)
        sema_diag(s, SEV_ERROR, 200, node_pos(ref), h, "unresolved name '%s'",
                  intern_str(s->in, ref->name, NULL));
    return d;
}

/* Q152: resolve one name use.  A name written inside a quote belongs to the
 * definition site: first the binders the expansion itself introduced (a
 * `const` or parameter written in the quote), then the names visible where
 * the quote was written (the `comptime fn` body and its unit), and never the
 * caller's lexical names, which is what makes the expansion hygienic.  A
 * name that arrived through a splice has no stamp and resolves in the caller,
 * exactly as written. */
HirDef *hyg_lookup_use(Sema *s, const HirScope *sc, Sym name, uint32_t hyg,
                       uint32_t seq_limit) {
    HirDef *d;

    if (hyg == 0)
        return scope_lookup(sc, name, 0, seq_limit);
    d = hyg_lookup_binder(sc, name, hyg, seq_limit);
    if (!d)
        d = hyg_lookup_defsite(s, hyg, name, seq_limit);
    return d;
}

/* The unit a node written inside a quote belongs to, for the access rules
 * that are stated per unit (a private field of §4.3a).  NULL for ordinary
 * source and for a name with no definition unit. */
HirUnit *hyg_defsite_unit(const Sema *s, const Node *n) {
    const HygEntry *e;

    if (!s || !n)
        return NULL;
    e = hyg_get(s, hyg_of((Sema *)s, n));
    return e && e->defscope ? e->defscope->unit : NULL;
}

const Node *hyg_ident_node(Sema *s, Sym name, Pos call) {
    Node *n = ast_alloc(s->ast, NK_IDENT, (Span){ call.file, call.off, call.off });

    n->name = name;
    return n;
}

bool hyg_ident_ok(const char *p, size_t n) {
    if (!p || n == 0)
        return false;
    if (!((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z') || p[0] == '_'))
        return false;
    for (size_t i = 1; i < n; i++) {
        char c = p[i];

        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_'))
            return false;
    }
    return kw_lookup(p, n) == KW_NONE;
}
