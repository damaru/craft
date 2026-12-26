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
    int space;          /* whitespace or a comment precedes the next token */
} LexCtx;

/* Appends a token and returns it. */
Token *lex_push(LexCtx *c, TokKind kind, size_t lo, size_t hi);

/* Length of a valid UTF-8 sequence starting at s (n bytes available), or 0. */
size_t lex_utf8(const unsigned char *s, size_t n);

/* Reports a lexical error at byte offset at. */
void lex_err(LexCtx *c, unsigned code, size_t at, const char *msg);

/* Each scans one literal starting at offset i, appends one token and reports
 * its own errors; returns the offset after it. */
size_t lex_number(LexCtx *c, size_t i);
size_t lex_string(LexCtx *c, size_t i);
size_t lex_raw(LexCtx *c, size_t i);
size_t lex_fstring(LexCtx *c, size_t i);
size_t lex_char(LexCtx *c, size_t i);

#endif
