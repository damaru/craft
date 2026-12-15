#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"

OriginId ast_origin_new(Ast *ast, Span quote, Span call, OriginId parent, Sym macro) {
    OriginId id;

    if (ast->caporigins == 0) {
        ast->caporigins = 8;
        ast->origins = xcalloc(ast->caporigins, sizeof *ast->origins);
        ast->norigins = 1;
    }
    if (ast->norigins == ast->caporigins) {
        ast->caporigins *= 2;
        ast->origins = xrealloc(ast->origins, ast->caporigins * sizeof *ast->origins);
    }
    id = (OriginId)ast->norigins++;
    ast->origins[id] = (Origin){ quote, call, parent, macro };
    return id;
}

const Origin *ast_origin(const Ast *ast, OriginId id) {
    if (id == 0 || id >= ast->norigins)
        return NULL;
    return &ast->origins[id];
}

Pos node_call_pos(const Ast *ast, const Node *n) {
    const Origin *o;

    if (n->org == 0)
        return node_pos(n);
    o = ast_origin(ast, n->org);
    if (!o)
        return node_pos(n);
    /* The *outermost* call site: an expansion can contain another expansion's
       output, and the note says "expanded from here" for the user's code, not
       for the intermediate macro (SY-M10).  Without the walk the note pointed
       at the inner call, which is itself generated text. */
    while (o->parent) {
        const Origin *up = ast_origin(ast, o->parent);

        if (!up)
            break;
        o = up;
    }
    return (Pos){ o->call.file, o->call.lo };
}

static NodeList clone_list(Ast *ast, NodeList src, OriginId org);

static const Node *clone(Ast *ast, const Node *n, OriginId org) {
    Node *c;

    if (!n)
        return NULL;
    c = ast_alloc(ast, (NodeKind)n->kind, n->span);
    c->aux = n->aux;
    c->flags = n->flags;
    /* A node that already carries an origin keeps it: a template node has none
       and takes ORG, while a spliced token from meta.parse (ISS-218) or from
       another expansion is private to the context it was written in, and must
       not become ordinary source on a repeated splice. */
    c->org = n->org ? n->org : org;
    c->name = n->name;
    c->val = n->val;
    c->a = clone(ast, n->a, org);
    c->b = clone(ast, n->b, org);
    c->c = clone(ast, n->c, org);
    c->d = clone(ast, n->d, org);
    c->e = clone(ast, n->e, org);
    c->list = clone_list(ast, n->list, org);
    c->list2 = clone_list(ast, n->list2, org);
    c->pragmas = clone_list(ast, n->pragmas, org);
    if (n->toks.n) {
        Token *v = arena_alloc(ast->arena, n->toks.n * sizeof *v);
        memcpy(v, n->toks.v, n->toks.n * sizeof *v);
        c->toks = (TokSlice){ v, n->toks.n };
    }
    return c;
}

static NodeList clone_list(Ast *ast, NodeList src, OriginId org) {
    NodeList out = { NULL, 0 };
    const Node **v;

    if (!src.n)
        return out;
    v = arena_alloc(ast->arena, src.n * sizeof *v);
    for (uint32_t i = 0; i < src.n; i++)
        v[i] = clone(ast, src.v[i], org);
    out.v = v;
    out.n = src.n;
    return out;
}

const Node *ast_splice_clone(Ast *ast, const Node *n, OriginId org) {
    return clone(ast, n, org);
}
