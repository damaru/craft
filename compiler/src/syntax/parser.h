#ifndef SC_SYNTAX_PARSER_H
#define SC_SYNTAX_PARSER_H

#include "ast.h"
#include "tok.h"

typedef enum ParseCat {
    PC_FILE, PC_ITEM, PC_ITEMS, PC_STMT, PC_STMTS, PC_BLOCK, PC_EXPR, PC_TYPE, PC_PATTERN, PC_IDENT,
    PC_PARAMS,        /* fn parameters incl. generic ones: comma list */
    PC_ARGS,          /* call arguments, neutral terms */
    PC_TYPE_ARGS, PC_CONSTRAINTS, PC_FIELD_INITS, PC_ARRAY_ELEMS, PC_TUPLE_ELEMS, PC_ARMS
} ParseCat;                             /* the list positions are those of Q152 */

typedef struct ParseOpts {
    bool compiler_unit;     /* intrinsic declarations allowed (prelude, std/meta, std/target, std/setjmp) */
    bool eager_branches;    /* also parse the branches of `when` (conformance tests) */
    bool dynamic;           /* dynamic mode (Q101); parse_file also sets it from the file pragma; parse_tokens takes it from here */
    bool splices;           /* parse_tokens: NK_SPLICE allowed (quote bodies only; E103 otherwise) */
    unsigned max_errors;    /* syntax diagnostics per file before giving up; 0 = 50 */
} ParseOpts;

/* All return NULL after reporting every syntax error (with recovery, Requirement 30) or the lexical errors. */
const Node *parse_file(Ast *ast, FileId f, const ParseOpts *o);          /* NK_FILE */
const Node *parse_buffer(Ast *ast, const char *path, const char *text, size_t len, const ParseOpts *o);
                                                /* registers a virtual file, then parse_file */
const Node *parse_tokens(Ast *ast, const Token *v, uint32_t n, ParseCat cat, OriginId org,
                         const ParseOpts *o);   /* splices iff o->splices; NK_SEQ for sequence categories;
                                                   org is stored on every node; n tokens, no TK_EOF needed */

#endif
