#include "lexer.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "ast_priv.h"
#include "codes.h"
#include "lex_priv.h"

Token *lex_push(LexCtx *c, TokKind kind, size_t lo, size_t hi) {
    Token *t;

    if (c->toks.n == c->toks.cap) {
        c->toks.cap = c->toks.cap ? c->toks.cap * 2 : 64;
        c->toks.v = xrealloc(c->toks.v, c->toks.cap * sizeof *c->toks.v);
    }
    t = &c->toks.v[c->toks.n++];
    memset(t, 0, sizeof *t);
    t->kind = (uint8_t)kind;
    t->lo = (uint32_t)lo;
    t->hi = (uint32_t)hi;
    t->file = c->file;
    t->flags = c->space ? TF_SPACE_BEFORE : 0;
    c->space = 0;
    return t;
}

void lex_err(LexCtx *c, unsigned code, size_t at, const char *msg) {
    Node n;

    memset(&n, 0, sizeof n);
    n.span.file = c->file;
    n.span.lo = (uint32_t)at;
    n.span.hi = (uint32_t)at;
    ast_diag(c->ast, SEV_ERROR, code, &n, "%s", msg);
    c->nerr++;
}

static int ident_start(unsigned char c) {
    return isalpha(c) || c == '_';
}

static int ident_cont(unsigned char c) {
    return isalnum(c) || c == '_';
}

size_t lex_utf8(const unsigned char *s, size_t n) {
    unsigned char c = s[0], lo = 0x80, hi = 0xbf;
    size_t len;

    if (c < 0x80)
        return 1;
    if (c >= 0xc2 && c <= 0xdf) {
        len = 2;
    } else if (c >= 0xe0 && c <= 0xef) {
        len = 3;
        if (c == 0xe0)
            lo = 0xa0;
        else if (c == 0xed)
            hi = 0x9f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        len = 4;
        if (c == 0xf0)
            lo = 0x90;
        else if (c == 0xf4)
            hi = 0x8f;
    } else {
        return 0;
    }
    if (n < len || s[1] < lo || s[1] > hi)
        return 0;
    for (size_t i = 2; i < len; i++)
        if (s[i] < 0x80 || s[i] > 0xbf)
            return 0;
    return len;
}

static Punct match_punct(const char *p, size_t n, size_t *len) {
    Punct best = P_NONE;

    *len = 0;
#define X(e, s) \
    if (n >= sizeof s - 1 && memcmp(p, s, sizeof s - 1) == 0 && sizeof s - 1 > *len) { \
        best = e; *len = sizeof s - 1; \
    }
    PUNCTS(X)
#undef X
    return best;
}

TokVec lex_span(Ast *ast, FileId f, uint32_t lo, uint32_t hi, unsigned *nerr) {
    LexCtx c;
    const char *t;
    size_t flen = 0, len, i;
    Token *v;
    TokVec tv;

    t = srcmap_text(ast_srcmap(ast), f, &flen);
    len = hi < flen ? (size_t)hi : flen;
    i = lo < len ? (size_t)lo : len;
    memset(&c, 0, sizeof c);
    c.ast = ast;
    c.file = f;
    c.text = t;
    c.len = len;

    if (i == 0 && len >= 3 && memcmp(t, "\xEF\xBB\xBF", 3) == 0)
        i = 3;

    while (i < len) {
        unsigned char ch = (unsigned char)t[i];
        size_t start;

        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            i++;
            c.space = 1;
            continue;
        }
        if (ch == '/' && i + 1 < len && t[i + 1] == '/') {
            i += 2;
            while (i < len && t[i] != '\n') {
                if ((unsigned char)t[i] >= 0x80) {
                    size_t u = lex_utf8((const unsigned char *)t + i, len - i);

                    if (u == 0)
                        lex_err(&c, E_100, i, "invalid UTF-8 in comment");
                    else
                        i += u - 1;
                }
                i++;
            }
            c.space = 1;
            continue;
        }
        if (ch == '/' && i + 1 < len && t[i + 1] == '*') {
            size_t at = i;
            i += 2;
            while (i + 1 < len && !(t[i] == '*' && t[i + 1] == '/')) {
                if ((unsigned char)t[i] >= 0x80) {
                    size_t u = lex_utf8((const unsigned char *)t + i, len - i);

                    if (u == 0)
                        lex_err(&c, E_100, i, "invalid UTF-8 in comment");
                    else
                        i += u - 1;
                }
                i++;
            }
            if (i + 1 >= len) {
                lex_err(&c, E_100, at, "unterminated comment");
                i = len;
                break;
            }
            i += 2;
            c.space = 1;
            continue;
        }

        start = i;
        if ((ch == 'f' && i + 1 < len && t[i + 1] == '"') ||
            ((ch == 'r' || ch == 'f') && i + 1 < len && t[i + 1] == 'f' &&
             i + 2 < len && t[i + 2] == '"') ||
            (ch == 'r' && i + 1 < len && t[i + 1] == 'f' &&
             i + 2 < len && t[i + 2] == '"')) {
            i = lex_fstring(&c, start);
            continue;
        }
        if (ch == 'r' && i + 1 < len && (t[i + 1] == '"' || t[i + 1] == '#')) {
            i = lex_raw(&c, start);
            continue;
        }
        if (ident_start(ch)) {
            Kw k;
            Sym sym;

            i++;
            while (i < len && ident_cont((unsigned char)t[i]))
                i++;
            sym = intern(ast_interner(ast), t + start, i - start);
            k = kw_lookup(t + start, i - start);
            if (i - start == 1 && t[start] == '_') {
                lex_push(&c, TK_UNDERSCORE, start, i);
            } else if (k != KW_NONE) {
                Token *tok = lex_push(&c, TK_KW, start, i);
                tok->id = (uint8_t)k;
                tok->sym = sym;
            } else {
                Token *tok = lex_push(&c, TK_IDENT, start, i);
                tok->sym = sym;
            }
            continue;
        }
        if (ch == '$') {
            size_t at = start;

            i++;
            if (i < len && ident_start((unsigned char)t[i])) {
                size_t s2 = i;
                Token *tok;

                i++;
                while (i < len && ident_cont((unsigned char)t[i]))
                    i++;
                tok = lex_push(&c, TK_SPLICE, start, i);
                tok->sym = intern(ast_interner(ast), t + s2, i - s2);
            } else {
                lex_err(&c, E_103, at, "'$' must be followed by a name");
                lex_push(&c, TK_SPLICE, start, i);
            }
            continue;
        }
        if (ch == '#') {
            lex_err(&c, E_110, start, "'#' directive form is not available here");
            i++;
            continue;
        }
        if (isdigit(ch)) {
            i = lex_number(&c, start);
            continue;
        }
        if (ch == '"') {
            i = lex_string(&c, start);
            continue;
        }
        if (ch == '\'') {
            i = lex_char(&c, start);
            continue;
        }
        {
            size_t plen = 0;
            Punct p = match_punct(t + i, len - i, &plen);

            if (p != P_NONE) {
                Token *tok = lex_push(&c, TK_PUNCT, start, start + plen);
                tok->id = (uint8_t)p;
                i += plen;
                continue;
            }
        }
        if (ch >= 0x80)
            lex_err(&c, E_100, start, "non-ASCII character in source");
        else
            lex_err(&c, E_100, start, "invalid character in source");
        i++;
    }

    lex_push(&c, TK_EOF, i, i);
    v = arena_alloc(ast_arena(ast), c.toks.n * sizeof *v);
    memcpy(v, c.toks.v, c.toks.n * sizeof *v);
    *nerr = c.nerr;
    tv.v = v;
    tv.n = (uint32_t)c.toks.n;
    free(c.toks.v);
    return tv;
}

TokVec lex_file(Ast *ast, FileId f, unsigned *nerr) {
    size_t len = 0;

    (void)srcmap_text(ast_srcmap(ast), f, &len);
    return lex_span(ast, f, 0, (uint32_t)len, nerr);
}
