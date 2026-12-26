/* The C lexer behind `cinclude` (cdecl.h, sema f02).

   The input is the preprocessed declaration text of cinc_pp.c: comments are
   gone, macros are expanded, and the positions come from `# 12 "file.h"` line
   markers. Nothing here can fail; a byte the lexer does not know becomes a
   CTK_BAD token and the parser records it as skipped (cdecl_parse_skip.c).

  Deliberately not here: trigraphs (a C99 implementation must translate them
  before tokenising, and the compiler we ask for the text has already done
  it) and universal character names beyond passing `\u` through as its
  bytes. Neither can change the shape of a declaration this reader has to
  understand. The C99 digraph spellings (6.4.6p2) are the preprocessor's
  output and are kept by `cc -E`, so they are translated here to the
  punctuators they stand for. */

#include "cdecl.h"

#include <stdlib.h>
#include <string.h>

typedef struct CLexer {
    Arena *ar;
    const char *src; size_t len, i;
    const char *file; uint32_t line, col;
    CTok *v; uint32_t n, cap;
} CLexer;

static bool ident0(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$';
}

static bool identc(int c) {
    return ident0(c) || (c >= '0' && c <= '9');
}

static bool digit(int c) { return c >= '0' && c <= '9'; }
static bool xdigit(int c) {
    return digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static CTok *push(CLexer *l, CTokKind kind, const char *p, uint32_t n) {
    if (l->n == l->cap) {
        uint32_t cap = l->cap ? l->cap * 2 : (l->len < 128 ? 16 : 512);
        CTok *v = arena_alloc(l->ar, cap * sizeof *v);

        if (l->v)
            memcpy(v, l->v, l->n * sizeof *v);
        l->v = v;
        l->cap = cap;
    }
    memset(&l->v[l->n], 0, sizeof l->v[l->n]);
    l->v[l->n].kind = kind;
    l->v[l->n].p = p;
    l->v[l->n].n = n;
    l->v[l->n].file = l->file;
    l->v[l->n].line = l->line;
    l->v[l->n].col = l->col;
    return &l->v[l->n++];
}

static int at(CLexer *l, size_t k) {
    return l->i + k < l->len ? (unsigned char)l->src[l->i + k] : -1;
}

static void advance(CLexer *l) {
    if (l->i >= l->len)
        return;
    if (l->src[l->i] == '\n') {
        l->line++;
        l->col = 1;
    } else {
        l->col++;
    }
    l->i++;
}

/* ---- line markers ---- */

/* `#` [ws] digits [ws] string [flags] atract the start of a line. Returns true
   when the line was a marker, and sets file/line for the following line. */
static bool line_marker(CLexer *l) {
    size_t j = l->i;
    char *name = NULL;
    unsigned long num = 0;
    bool have = false;

    j++;
    while (j < l->len && (l->src[j] == ' ' || l->src[j] == '\t'))
        j++;
    while (j < l->len && digit((unsigned char)l->src[j])) {
        if (num < 100000000ul)
            num = num * 10 + (unsigned long)(l->src[j] - '0');
        j++;
        have = true;
    }
    if (!have)
        return false;
    while (j < l->len && (l->src[j] == ' ' || l->src[j] == '\t'))
        j++;
    if (j < l->len && l->src[j] == '"') {
        size_t b = ++j;

        while (j < l->len && l->src[j] != '"' && l->src[j] != '\n')
            j++;
        name = arena_strndup(l->ar, l->src + b, j - b);
        if (j < l->len && l->src[j] == '"')
            j++;
    }
    while (j < l->len && l->src[j] != '\n')
        j++;
    l->i = j;
    if (name)
        l->file = name;
    l->line = (uint32_t)num;
    l->col = 1;
    /* The marker applies to the next line, whose newline advance counts. */
    if (l->i < l->len)
        advance(l);
    l->line = (uint32_t)num;
    return true;
}

/* `#` [ws] `pragma`... to the end of the line. gcc keeps pragmas in its
   preprocessed output (`#pragma GCC diagnostic push` in <stdint.h>), and a
   pragma is a preprocessing directive, not a declaration: dropping the line
   like a line marker keeps the parser from reading its words as a broken
   declaration. Returns false, leaving the cursor untouched, when the line
   is not a pragma. */
static bool pragma_line(CLexer *l) {
    size_t j = l->i + 1;

    while (j < l->len && (l->src[j] == ' ' || l->src[j] == '\t'))
        j++;
    if (l->len - j < 6 || memcmp(l->src + j, "pragma", 6) != 0)
        return false;
    j += 6;
    if (j < l->len && identc((unsigned char)l->src[j]))
        return false;              /* `#pragmatic`, not this directive */
    while (l->i < l->len && l->src[l->i] != '\n')
        advance(l);
    return true;
}

/* ---- literals ---- */

static uint32_t hexval(int c) {
    if (c >= '0' && c <= '9')
        return (uint32_t)(c - '0');
    if (c >= 'a' && c <= 'f')
        return (uint32_t)(c - 'a' + 10);
    return (uint32_t)(c - 'A' + 10);
}

/* A pp-number (C99 6.4.8): a digit, then digits, letters, `_`, `.`, and a sign
   after an exponent letter. */
static void number(CLexer *l) {
    size_t b = l->i, e;
    bool isflt = false;
    bool ishex = false;
    CTok *t;
    char *text;

    if (at(l, 0) == '0' && (at(l, 1) == 'x' || at(l, 1) == 'X'))
        ishex = true;
    /* C99 6.4.4.2: `.5` is a floating constant; the leading `.` is part of
       the pp-number before the loop below tests a second `.`. */
    if (at(l, 0) == '.')
        isflt = true;
    advance(l);
    for (;;) {
        int c = at(l, 0);

        if (c < 0)
            break;
        if (digit(c) || identc(c)) {
            if (!ishex && (c == 'e' || c == 'E'))
                isflt = true;
            if (ishex && (c == 'p' || c == 'P'))
                isflt = true;
            advance(l);
            continue;
        }
        if (c == '.' && !isflt) {
            isflt = true;
            advance(l);
            continue;
        }
        if ((c == '+' || c == '-') &&
            (l->src[l->i - 1] == 'e' || l->src[l->i - 1] == 'E' ||
             l->src[l->i - 1] == 'p' || l->src[l->i - 1] == 'P')) {
            advance(l);
            continue;
        }
        break;
    }
    e = l->i;
    text = arena_strndup(l->ar, l->src + b, e - b);
    t = push(l, isflt ? CTK_FLOAT : CTK_INT, l->src + b, (uint32_t)(e - b));
    if (isflt)
        return;
    {
        uint64_t v = 0;
        bool over = false;
        unsigned base = 10;
        size_t p = 0;

        if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
            base = 16;
            p = 2;
        } else if (text[0] == '0' && (text[1] == 'b' || text[1] == 'B')) {
            base = 2;
            p = 2;
        } else if (text[0] == '0') {
            base = 8;
        }
        for (; text[p]; p++) {
            unsigned d;

            if (text[p] == 'u' || text[p] == 'U') { t->flags |= CTF_UNSIGNED; continue; }
            if (text[p] == 'l' || text[p] == 'L') {
                uint32_t bit = (t->flags & (CTF_LONG | CTF_LLONG)) ? CTF_LLONG : CTF_LONG;

                t->flags |= bit;
                continue;
            }
            if (!(xdigit((unsigned char)text[p])))
                continue;
            d = hexval((unsigned char)text[p]);
            if ((unsigned)d >= base) { over = true; continue; }
            if (v > (UINT64_MAX - d) / base) { over = true; continue; }
            v = v * base + d;
        }
        if (over)
            t->flags |= CTF_OVERFLOW;
        t->ival = v;
        if (v > (uint64_t)INT64_MAX)
            t->flags |= CTF_UNSIGNED;
    }
}

/* A string or character literal; `q` is the quote. Decodes the escapes into
   arena memory so a string macro is a byte string, not source text. */
static void quoted(CLexer *l, int q) {
    size_t b = l->i;
    size_t scan = l->i + 1;
    uint8_t *out;
    size_t on = 0;
    CTok *t;

    while (scan < l->len && l->src[scan] != q && l->src[scan] != '\n') {
        if (l->src[scan] == '\\' && scan + 1 < l->len)
            scan += 2;
        else
            scan++;
    }
    out = arena_alloc(l->ar, (scan - (l->i + 1)) + 1);

    advance(l);
    while (l->i < l->len && at(l, 0) != q && at(l, 0) != '\n') {
        int c = at(l, 0);

        if (c != '\\') {
            out[on++] = (uint8_t)c;
            advance(l);
            continue;
        }
        advance(l);
        c = at(l, 0);
        if (c < 0)
            break;
        advance(l);
        switch (c) {
        case 'n': out[on++] = '\n'; break;
        case 't': out[on++] = '\t'; break;
        case 'r': out[on++] = '\r'; break;
        case 'a': out[on++] = 7; break;
        case 'b': out[on++] = 8; break;
        case 'f': out[on++] = 12; break;
        case 'v': out[on++] = 11; break;
        case '\\': out[on++] = '\\'; break;
        case '\'': out[on++] = '\''; break;
        case '"': out[on++] = '"'; break;
        case '?': out[on++] = '?'; break;
        case 'x':
            {
                uint32_t v = 0;

                while (xdigit(at(l, 0))) {
                    v = v * 16 + hexval(at(l, 0));
                    advance(l);
                }
                out[on++] = (uint8_t)v;
            }
            break;
        default:
            if (c >= '0' && c <= '7') {
                uint32_t v = (uint32_t)(c - '0');
                int k = 0;

                while (k < 2 && at(l, 0) >= '0' && at(l, 0) <= '7') {
                    v = v * 8 + (uint32_t)(at(l, 0) - '0');
                    advance(l);
                    k++;
                }
                out[on++] = (uint8_t)v;
            } else if (c == 'u' || c == 'U') {
                /* \u00e9: keep the low byte; a header cannot make a
                   declaration's shape depend on it. */
                uint32_t v = 0;

                while (xdigit(at(l, 0))) {
                    v = v * 16 + hexval(at(l, 0));
                    advance(l);
                }
                out[on++] = (uint8_t)v;
            } else {
                out[on++] = (uint8_t)c;
            }
            break;
        }
    }
    if (at(l, 0) == q)
        advance(l);
    t = push(l, q == '"' ? CTK_STRING : CTK_CHAR, l->src + b, (uint32_t)(l->i - b));
    t->sval = out;
    t->slen = on;
    /* An optional encoding prefix (L, u, U, u8) was consumed as part of the
       identifier that preceded the quote; a character constant with more than
       one byte is an implementation-defined multi-character constant, whose
       value this reader does not model, so it keeps byte 0 only when the
       literal is a single character. */
    if (q == '\'') {
        uint64_t v = 0;

        for (size_t k = on; k > 0; k--)
            v = (v << 8) | out[k - 1];
        t->ival = v;
    }
}

/* ---- punctuators ---- */

static const char *const puncts[] = {
    "<<=", ">>=", "...", "->*", "##",
    "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
    "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "::", ".*",
    NULL
};

/* C99 6.4.6p2: the alternative punctuator spellings. `cc -E` keeps them, so
   a header written with them reaches this lexer as-is; each is one token with
   the primary spelling, which is what the parser matches. */
static const struct { const char *from, *to; } digraphs[] = {
    { "%:%:", "##" }, { "<:", "[" }, { ":>", "]" }, { "<%", "{" },
    { "%>", "}" }, { "%:", "#" }, { NULL, NULL }
};

static bool punctuator(CLexer *l) {
    size_t b = l->i;

    for (uint32_t k = 0; digraphs[k].from; k++) {
        size_t n = strlen(digraphs[k].from);

        if (b + n <= l->len && memcmp(l->src + b, digraphs[k].from, n) == 0) {
            for (size_t m = 0; m < n; m++)
                advance(l);
            push(l, CTK_PUNCT, digraphs[k].to, (uint32_t)strlen(digraphs[k].to));
            return true;
        }
    }
    for (uint32_t k = 0; puncts[k]; k++) {
        size_t n = strlen(puncts[k]);

        if (b + n <= l->len && memcmp(l->src + b, puncts[k], n) == 0) {
            for (size_t m = 0; m < n; m++)
                advance(l);
            push(l, CTK_PUNCT, l->src + b, (uint32_t)n);
            return true;
        }
    }
    if (strchr("[]{}().,;:?~!+-*/%<>=&|^#", (unsigned char)at(l, 0))) {
        advance(l);
        push(l, CTK_PUNCT, l->src + b, 1);
        return true;
    }
    return false;
}

const CTok *clex_run(Arena *ar, const char *src, size_t len,
                     const char *file, uint32_t *nout) {
    CLexer l;
    CTok *v;

    memset(&l, 0, sizeof l);
    l.ar = ar;
    l.src = src;
    l.len = len;
    l.file = file ? file : "<cinclude>";
    l.line = 1;
    l.col = 1;

    while (l.i < len) {
        int c = at(&l, 0);
        size_t b;
        bool bol = l.col == 1;

        if (c == '\n' || c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') {
            advance(&l);
            continue;
        }
        if (c == '#' && bol) {
            if (line_marker(&l))
                continue;
            if (pragma_line(&l))
                continue;
        }
        if (c == '/' && at(&l, 1) == '*') {
            advance(&l);
            advance(&l);
            while (l.i < len && !(at(&l, 0) == '*' && at(&l, 1) == '/'))
                advance(&l);
            if (l.i < len) {
                advance(&l);
                advance(&l);
            }
            continue;
        }
        if (c == '/' && at(&l, 1) == '/') {
            while (l.i < len && at(&l, 0) != '\n')
                advance(&l);
            continue;
        }
        if (ident0(c)) {
            b = l.i;
            advance(&l);
            while (identc(at(&l, 0)))
                advance(&l);
            /* An encoding prefix binds to the quote that follows it. */
            if ((at(&l, 0) == '"' || at(&l, 0) == '\'')) {
                size_t n = l.i - b;
                const char *s = l.src + b;
                bool pre = (n == 1 && (s[0] == 'L' || s[0] == 'u' || s[0] == 'U')) ||
                           (n == 2 && s[0] == 'u' && s[1] == '8');

                if (pre) {
                    int q = at(&l, 0);
                    quoted(&l, q);
                    /* The token's spelling starts at the prefix. */
                    l.v[l.n - 1].p = s;
                    l.v[l.n - 1].n = (uint32_t)(l.i - b);
                    continue;
                }
            }
            push(&l, CTK_IDENT, l.src + b, (uint32_t)(l.i - b));
            continue;
        }
        if (digit(c) || (c == '.' && digit(at(&l, 1)))) {
            number(&l);
            continue;
        }
        if (c == '"' || c == '\'') {
            quoted(&l, c);
            continue;
        }
        if (punctuator(&l))
            continue;
        b = l.i;
        advance(&l);
        push(&l, CTK_BAD, l.src + b, 1);
    }
    push(&l, CTK_EOF, l.src + len, 0);
    v = l.v;
    if (nout)
        *nout = l.n - 1;
    return v;
}

bool ctok_is(const CTok *t, const char *s) {
    size_t n = strlen(s);

    if (!t || !t->p || t->n != n)
        return false;
    return memcmp(t->p, s, n) == 0;
}

const char *ctok_kind_name(CTokKind k) {
    switch (k) {
    case CTK_EOF: return "end of input";
    case CTK_IDENT: return "identifier";
    case CTK_KEYWORD: return "keyword";
    case CTK_INT: return "integer";
    case CTK_FLOAT: return "float";
    case CTK_STRING: return "string";
    case CTK_CHAR: return "character";
    case CTK_PUNCT: return "punctuator";
    case CTK_LINE: return "line marker";
    case CTK_BAD: return "unrecognised byte";
    }
    return "token";
}
