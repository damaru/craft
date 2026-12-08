#ifndef SC_SYNTAX_LEXER_H
#define SC_SYNTAX_LEXER_H

#include "tok.h"

typedef struct TokVec { const Token *v; uint32_t n; } TokVec;      /* v[n-1] is TK_EOF; arena-owned */

/* Lexes the text of file f. Reports every lexical error to ast_diags(ast) (E100-E103, E110, E112,
   E115). Returns the tokens (also on error, errors skipped) and sets *nerr. */
TokVec lex_file(Ast *ast, FileId f, unsigned *nerr);

#endif
