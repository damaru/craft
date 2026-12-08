#ifndef SC_SYNTAX_AST_PRIV_H
#define SC_SYNTAX_AST_PRIV_H

#include "ast.h"

/* Private AST constructors.  Included only by the syntax library, because
 * Node is writable only there. */

void words_init(Interner *in, Words *w);

Node *ast_alloc(Ast *ast, NodeKind kind, Span span);   /* assigns the next id */
void ast_set_node(Ast *ast, NodeId id, const Node *n);

#endif
