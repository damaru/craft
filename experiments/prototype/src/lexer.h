#ifndef SAFEC_LEXER_H
#define SAFEC_LEXER_H

#include <stddef.h>

#include "ast.h"

typedef enum TokKind {
    TK_EOF,
    TK_ID,
    TK_NUM,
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
void toks_free(Toks *t);

#endif
