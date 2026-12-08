#ifndef SC_SYNTAX_LEX_PRIV_H
#define SC_SYNTAX_LEX_PRIV_H

#include "ast.h"
#include "tok.h"

typedef struct { Token *v; size_t n, cap; } TokBuf;

typedef struct {
    Ast *ast;
    FileId file;
    const char *text;
    size_t len;
    TokBuf toks;
    unsigned nerr;
} LexCtx;

/* Each scans one literal starting at offset i, appends one token and reports
 * its own errors through the context; returns the offset after it. */
size_t lex_number(LexCtx *c, size_t i);
size_t lex_string(LexCtx *c, size_t i);
size_t lex_raw(LexCtx *c, size_t i);
size_t lex_char(LexCtx *c, size_t i);

/* Appends a token and returns a pointer to it. */
Token *lex_push(LexCtx *c, TokKind kind, uint32_t lo, uint32_t hi);

#endif
