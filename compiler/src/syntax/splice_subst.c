#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"

typedef struct {
    const SpliceBind *binds;
    size_t n;
    int *uses;
} Sub;

static const SpliceBind *lookup(Sub *s, Sym name) {
    for (size_t i = 0; i < s->n; i++)
        if (s->binds[i].name == name)
            return &s->binds[i];
    return NULL;
}

static size_t index_of(Sub *s, const SpliceBind *b) {
    return (size_t)(b - s->binds);
}

static NodeList subst_list(Ast *ast, NodeList src, OriginId org, Sub *s);

static const Node *subst_node(Ast *ast, const Node *n, OriginId org, Sub *s) {
    const SpliceBind *b;
    Node *c;

    if (!n)
        return NULL;
    if (n->kind == NK_SPLICE) {
        b = lookup(s, n->name);
        if (b) {
            size_t i = index_of(s, b);
            int first = s->uses[i]++ == 0;

            if (b->node)
                return first ? b->node : ast_splice_clone(ast, b->node, org);
            if (b->list.n)
                return first ? b->list.v[0] : ast_splice_clone(ast, b->list.v[0], org);
            /* An empty splice stands for nothing: not for the `$name` itself
               (Q152 empty-splice rule). */
            return NULL;
        }
    }
    c = ast_alloc(ast, (NodeKind)n->kind, n->span);
    c->aux = n->aux;
    c->flags = n->flags;
    c->org = org;
    c->name = n->name;
    c->val = n->val;
    c->a = subst_node(ast, n->a, org, s);
    c->b = subst_node(ast, n->b, org, s);
    c->c = subst_node(ast, n->c, org, s);
    c->d = subst_node(ast, n->d, org, s);
    c->e = subst_node(ast, n->e, org, s);
    c->list = subst_list(ast, n->list, org, s);
    c->list2 = subst_list(ast, n->list2, org, s);
    c->pragmas = subst_list(ast, n->pragmas, org, s);
    /* `fn $name(...)`: NK_FN.e carried the splice node; after substitution it
       holds the bound name node, which becomes the declaration's name. It
       stays on the node so item expansion can tell a spliced name (which
       binds in the calling unit) from a literal one (hygienic). */
    if (c->kind == NK_FN && c->e && c->e->kind == NK_IDENT)
        c->name = c->e->name;
    /* `($name) =>...`: the parameter node keeps the splice's node in `e`;
       after substitution it holds the bound name, which becomes the binder's
       name and marks the binder as caller source (Q152). */
    if ((c->kind == NK_PARAM || c->kind == NK_GPARAM) && c->e &&
        c->e->kind == NK_IDENT)
        c->name = c->e->name;
    /* `var $name` / `const $name`: the binder node carries the splice in
       `e`; after substitution it holds the bound identifier. */
    if (c->kind == NK_DOT && c->b && c->b->kind == NK_IDENT)
        c->name = c->b->name;
    if (c->kind == NK_FIELD_INIT && c->b && c->b->kind == NK_IDENT)
        c->name = c->b->name;
    if (c->kind == NK_DOT && c->b && c->b->kind == NK_IDENT)
        c->name = c->b->name;
    if (c->kind == NK_PAT_BIND && c->e) {
        if (c->e->kind == NK_IDENT || c->e->kind == NK_PAT_BIND) {
            c->name = c->e->name;
            c->span = c->e->span;
            c->org = c->e->org;
        } else {
            return c->e;               /* `$pat` stands for a whole pattern */
        }
    }
    if (n->toks.n) {
        Token *v = arena_alloc(ast->arena, n->toks.n * sizeof *v);
        memcpy(v, n->toks.v, n->toks.n * sizeof *v);
        c->toks = (TokSlice){ v, n->toks.n };
    }
    return c;
}

static NodeList subst_list(Ast *ast, NodeList src, OriginId org, Sub *s) {
    NodeList out = { NULL, 0 };
    const Node **v;
    uint32_t w = 0, cap = 0;

    if (!src.n)
        return out;
    /* A list splice contributes b->list.n elements, not the one slot it
       occupies in `src`, so the destination is sized from what it will
       receive and not from the template's element count (SY-C1). This pass
       is pure: it looks bindings up without consuming a `uses` credit, so the
       substitution below still sees the same first/rest sequence. */
    for (uint32_t i = 0; i < src.n; i++) {
        const Node *e = src.v[i];
        const SpliceBind *b;

        if (e && e->kind == NK_SPLICE && (b = lookup(s, e->name)) != NULL) {
            cap += b->list.n ? b->list.n : (b->node ? 1 : 0);
            continue;
        }
        cap++;
    }
    v = arena_alloc(ast->arena, (cap ? cap : 1) * sizeof *v);
    for (uint32_t i = 0; i < src.n; i++) {
        const Node *e = src.v[i];
        const SpliceBind *b;

        if (e && e->kind == NK_SPLICE && (b = lookup(s, e->name)) != NULL) {
            size_t bi = index_of(s, b);
            int first = s->uses[bi]++ == 0;

            if (b->list.n) {
                for (uint32_t k = 0; k < b->list.n; k++)
                    v[w++] = first ? b->list.v[k] : ast_splice_clone(ast, b->list.v[k], org);
            } else if (b->node) {
                v[w++] = first ? b->node : ast_splice_clone(ast, b->node, org);
            }
            /* else: an empty splice contributes no element at all. */
            continue;
        }
        v[w++] = subst_node(ast, e, org, s);
    }
    out.v = v;
    out.n = w;
    return out;
}

const Node *ast_splice_subst(Ast *ast, const Node *tmpl, OriginId org,
                             const SpliceBind *binds, size_t n) {
    Sub s;
    const Node *c;

    s.binds = binds;
    s.n = n;
    s.uses = xcalloc(n ? n : 1, sizeof *s.uses);

    c = (Node *)subst_node(ast, tmpl, org, &s);
    free(s.uses);
    return c;
}
