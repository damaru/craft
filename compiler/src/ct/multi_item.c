#include "multi_item.h"

#include <string.h>

#include "hyg_stamp.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "value.h"

/* Q152: "a `decl` quote may hold any number of items and an item-level
 * `comptime fn` call expands to all of them in order, each checked where it lands
 * ... an item declared by an item-level expansion binds its name in the
 * calling unit only when the name came from a splice (`$name`), literally
 * written names are hygienic (private to the expansion)" and "identifiers
 * that arrive through splices bind each other by name within one
 * expansion".  This file gives every expansion one fresh scope and one
 * fresh stamp: an item is declared in that scope as it is built, so a later
 * item of the same expansion sees an earlier one, while the scope itself is
 * private to the expansion. */

/* Fuel: an item expansion does one item's worth of work per element, and the
 * elements come from the token tree the driver (expand_call.c) has already
 * charged one step per node for, so this file charges nothing itself. */

static void push(Sema *s, HirDefs *ds, HirDef *d) {
    HirDef **v = arena_alloc(s->arena, (ds->n + 1) * sizeof *v);

    if (ds->n)
        memcpy(v, ds->v, ds->n * sizeof *v);
    v[ds->n++] = d;
    ds->v = v;
}

int ct_multi_begin(Sema *s, HirUnit *u, HirScope *caller, OriginId org, HirDef *macro,
                   Pos at, CtMulti *m) {
    memset(m, 0, sizeof *m);
    m->at = at;
    /* The instantiation already registered a stamp for this origin and its
       definition site; reuse it so an item and a use inside it that share an
       expansion share one stamp (Q152). */
    m->hyg = hyg_of_origin(s, org);
    if (!m->hyg)
        m->hyg = hyg_new(s, org, macro, s->ct_defsite ? s->ct_defsite : caller, at);
    m->scope = scope_new(s, caller, 6);
    m->scope->unit = u;
    return 0;
}

int ct_multi_add(Sema *s, CtMulti *m, const Node *decl) {
    HirDef *d;

    if (!decl)
        return 0;                       /* an empty expansion is legal: no items */
    if (decl->kind == NK_SEQ) {
        for (uint32_t i = 0; i < decl->list.n; i++)
            if (ct_multi_add(s, m, decl->list.v[i]))
                return 1;
        return 0;
    }
    if (decl->kind == NK_TOKTREE) {
        ParseOpts po;
        const Node *seq;

        memset(&po, 0, sizeof po);
        seq = parse_tokens(s->ast, decl->toks.v, decl->toks.n, PC_ITEMS, decl->org, &po);
        if (!seq)
            return 1;
        return ct_multi_add(s, m, seq);
    }
    /* A name that arrived through a splice binds in the calling unit (Q152);
     * a literal name is hygienic and stays private to the expansion.  There
     * are two ways to arrive through a splice: the bound name node
     * ast_splice_subst leaves on NK_FN (`fn $name`), and a whole item brought
     * in by a list splice (`$parts`).  Every node cloned from the template
     * carries this expansion's origin, so a literal item's stamp is m->hyg; an
     * item whose stamp is anything else -- 0 for plain source, or another
     * expansion's origin -- came through a splice.  (The comparison used to be
     * `== 0`, which only held while the element clone threw its origin away;
     * splice_seq.c's push_node_as keeps it now, CM-H3.) */
    {
        uint32_t h = hyg_key(s, decl);
        bool spliced = (decl->kind == NK_FN && decl->e && decl->e->kind == NK_IDENT);

        /* A name that arrived through a splice binds in the calling unit.  An
         * item with no hygienic stamp of its own (h == 0: plain source, or
         * meta.ident's token) is such a splice; so is a `fn $name`.  An item
         * whose nodes carry an expansion's stamp -- this quote's m->hyg, or a
         * meta.parse call's own fresh origin (ISS-218) -- was written inside
         * that hygienic context and keeps its stamp: it is private to it, and
         * the caller cannot name it.  (The comparison used to be against
         * m->hyg alone, which made every parsed declaration look spliced.) */
        if (h == 0 && !(decl->kind == NK_FN && decl->e))
            spliced = true;

        d = hir_item(s, m->scope, decl);
        if (!d)
            return 0;
        /* A spliced name is caller source: it binds in the calling unit with
           the caller's stamp (0), so ordinary uses there see it.  A hygienic
           name keeps its own stamp (or this expansion's) and stays private. */
        d->hyg = spliced ? 0 : (h ? h : m->hyg);
        d->seq = m->items.n + 1;
        if (d->name) {
            d->flags |= DF_GENERATED;
            if (!spliced)
                d->flags |= DF_HYGIENIC;
            else if (m->scope->parent)
                scope_declare(m->scope->parent, d);
        }
    }
    push(s, &m->items, d);
    return 0;
}

int ct_multi_expand(Sema *s, CtMulti *m, const CtVal *decl) {
    ParseOpts po;
    const Node *seq;

    if (!decl || decl->k != CV_TOKEN)
        return 0;
    if (decl->as.tok.node)
        return ct_multi_add(s, m, decl->as.tok.node);
    memset(&po, 0, sizeof po);
    seq = parse_tokens(s->ast, decl->as.tok.toks.v, decl->as.tok.toks.n, PC_ITEMS, 0, &po);
    if (!seq)
        return 1;
    return ct_multi_add(s, m, seq);
}
