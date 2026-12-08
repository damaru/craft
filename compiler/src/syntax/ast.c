#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"

Ast *ast_new(Arena *arena, Interner *in, SrcMap *sm, Diags *diags) {
    Ast *ast = xcalloc(1, sizeof *ast);

    ast->arena = arena;
    ast->in = in;
    ast->sm = sm;
    ast->diags = diags;
    ast->capnodes = 16;
    ast->nodes = xcalloc(ast->capnodes, sizeof *ast->nodes);
    ast->nnodes = 1;
    words_init(in, &ast->words);
    return ast;
}

void ast_free(Ast *ast) {
    if (!ast)
        return;
    free(ast->nodes);
    free(ast->origins);
    free(ast);
}

Arena *ast_arena(const Ast *ast) { return ast->arena; }
Interner *ast_interner(const Ast *ast) { return ast->in; }
SrcMap *ast_srcmap(const Ast *ast) { return ast->sm; }
Diags *ast_diags(const Ast *ast) { return ast->diags; }
const Words *ast_words(const Ast *ast) { return &ast->words; }

const Node *ast_node(const Ast *ast, NodeId id) {
    if (id == 0 || id >= ast->nnodes)
        return NULL;
    return ast->nodes[id];
}

NodeId ast_max_id(const Ast *ast) {
    return (NodeId)(ast->nnodes - 1);
}

Node *ast_alloc(Ast *ast, NodeKind kind, Span span) {
    Node *n;

    if (ast->nnodes == ast->capnodes) {
        ast->capnodes *= 2;
        ast->nodes = xrealloc(ast->nodes, ast->capnodes * sizeof *ast->nodes);
    }
    n = arena_alloc(ast->arena, sizeof *n);
    memset(n, 0, sizeof *n);
    n->kind = (uint16_t)kind;
    n->span = span;
    n->id = (NodeId)ast->nnodes;
    ast->nodes[ast->nnodes++] = n;
    return n;
}

const char *node_text(const Ast *ast, Sym s) {
    const char *text = intern_str(ast->in, s, NULL);

    return text ? text : "";
}

Pos node_pos(const Node *n) {
    Pos p = { n->span.file, n->span.lo };

    return p;
}
