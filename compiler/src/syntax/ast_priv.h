#ifndef SC_SYNTAX_AST_PRIV_H
#define SC_SYNTAX_AST_PRIV_H

#include "ast.h"

/* Private AST constructors.  Included only by the syntax library, because
 * Node is writable only there. */

struct Ast {
    Arena *arena;
    Interner *in;
    SrcMap *sm;
    Diags *diags;
    Words words;
    Node **nodes;          /* index 0 unused; ids are nonzero */
    size_t nnodes, capnodes;
    Origin *origins;
    size_t norigins, caporigins;
};

void words_init(Interner *in, Words *w);

Node *ast_alloc(Ast *ast, NodeKind kind, Span span);   /* assigns the next id */

#endif
