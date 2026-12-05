#ifndef SAFEC_LEXER_H
#define SAFEC_LEXER_H

#include <stddef.h>

#include "ast.h"

typedef enum TokKind {
    TK_EOF,
    TK_ID,
    TK_NUM,      /* integer literal: dec, 0x, 0o, 0b, with '_' */
    TK_FLOAT,
    TK_CHAR,
    TK_DUR,      /* duration literal: 250ms 5s 2m 1h */
    TK_STR,
    TK_OP
} TokKind;

typedef struct Tok {
    TokKind kind;
    const char *p;
    size_t len;
    int line;
} Tok;

typedef struct Toks {
    Tok *v;
    size_t n;
    size_t cap;
} Toks;

int lex(const char *src, size_t n, Toks *out, Diag *d);
/* A reserved word of spec/grammar.md 1 (they stay TK_ID tokens). */
int is_reserved(const Tok *t);
void toks_free(Toks *t);

#endif
