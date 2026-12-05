#include <stdlib.h>
#include <string.h>

#include "lexer.h"

/* Token rules follow TOKEN_RE in spike/safec_spike.py. Two-character
 * compound assignments `+=` and `-=` are added: the spike lexes them as two
 * tokens, but the M1 scope requires them. */

static const char *const OPS[] = {
    "...", "..=", "..", "->", "=>", "==", "!=", "<=", ">=", "&&", "||",
    "<<", ">>", "+=", "-=", "*=", "/=", "%=", NULL
};
static const char OPS1[] = "-+*/%<>=!&^|~()[]{};:,.$@";

static int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int is_hex(char c)
{
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static int is_idstart(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int is_idchar(char c)
{
    return is_idstart(c) || is_digit(c);
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static size_t match_op(const char *s, size_t pos, size_t n)
{
    for (int i = 0; OPS[i]; i++) {
        size_t k = strlen(OPS[i]);

        if (pos + k <= n && memcmp(s + pos, OPS[i], k) == 0)
            return k;
    }
    if (s[pos] != '\0' && strchr(OPS1, s[pos]) != NULL)
        return 1;
    return 0;
}

/* Advances *pos past a string literal starting at *pos; counts newlines. */
static int scan_string(const char *s, size_t n, size_t *pos, int *line)
{
    size_t i = *pos + 1;

    while (i < n) {
        if (s[i] == '"') {
            *pos = i + 1;
            return 1;
        }
        if (s[i] == '\\') {
            if (i + 1 >= n || s[i + 1] == '\n')
                return 0;
            i += 2;
            continue;
        }
        if (s[i] == '\n')
            (*line)++;
        i++;
    }
    return 0;
}

static void push(Toks *t, TokKind k, const char *p, size_t len, int line)
{
    if (t->n == t->cap) {
        t->cap = t->cap ? 2 * t->cap : 256;
        t->v = realloc(t->v, t->cap * sizeof *t->v);
        if (!t->v)
            die("out of memory");
    }
    t->v[t->n++] = (Tok){k, p, len, line};
}

static void bad_char(Diag *d, int line, unsigned char c)
{
    d->line = line;
    d->code = 100;
    if (c == '#') {
        d->code = 110;
        snprintf(d->msg, sizeof d->msg, "C preprocessor directive; SafeC has no '#' (use include(\"file.sc\") or pragma)");
    } else if (c >= 0x20 && c < 0x7f)
        snprintf(d->msg, sizeof d->msg, "unexpected character '%c'", c);
    else
        snprintf(d->msg, sizeof d->msg, "unexpected byte 0x%02X", c);
}

int lex(const char *src, size_t n, Toks *out, Diag *d)
{
    size_t pos = 0;
    int line = 1;

    out->v = NULL;
    out->n = 0;
    out->cap = 0;
    while (pos < n) {
        char c = src[pos];
        size_t start = pos;
        int tl = line;
        TokKind kind;
        size_t k;

        if (is_space(c)) {
            if (c == '\n')
                line++;
            pos++;
            continue;
        }
        if (c == '/' && pos + 1 < n && src[pos + 1] == '/') {
            while (pos < n && src[pos] != '\n')
                pos++;
            continue;
        }
        if (is_digit(c)) {
            kind = TK_NUM;
            if (c == '0' && pos + 2 < n && (src[pos + 1] == 'x' || src[pos + 1] == 'X')
                    && is_hex(src[pos + 2])) {
                pos += 2;
                while (pos < n && is_hex(src[pos]))
                    pos++;
            } else if (c == '0' && pos + 2 < n && (src[pos + 1] == 'o' || src[pos + 1] == 'O' ||
                       src[pos + 1] == 'b' || src[pos + 1] == 'B') && is_digit(src[pos + 2])) {
                pos += 2;
                while (pos < n && is_digit(src[pos]))
                    pos++;
            } else {
                while (pos < n && is_digit(src[pos]))
                    pos++;
                if (pos + 1 < n && src[pos] == '.' && is_digit(src[pos + 1])) {
                    pos++;
                    while (pos < n && is_digit(src[pos]))
                        pos++;
                }
                if (pos < n && (src[pos] == 'e' || src[pos] == 'E')) {
                    size_t q = pos + 1;

                    if (q < n && (src[q] == '+' || src[q] == '-'))
                        q++;
                    if (q < n && is_digit(src[q])) {
                        pos = q;
                        while (pos < n && is_digit(src[pos]))
                            pos++;
                    }
                }
            }
        } else if (c == '"') {
            kind = TK_STR;
            if (!scan_string(src, n, &pos, &line)) {
                d->line = tl;
                d->code = 100;
                snprintf(d->msg, sizeof d->msg, "unterminated string literal");
                toks_free(out);
                return -1;
            }
        } else if ((k = match_op(src, pos, n)) > 0) {
            kind = TK_OP;
            pos += k;
        } else if (is_idstart(c)) {
            kind = TK_ID;
            while (pos < n && is_idchar(src[pos]))
                pos++;
        } else {
            bad_char(d, line, (unsigned char)c);
            toks_free(out);
            return -1;
        }
        push(out, kind, src + start, pos - start, tl);
    }
    push(out, TK_EOF, src + n, 0, line);
    return 0;
}

void toks_free(Toks *t)
{
    free(t->v);
    t->v = NULL;
    t->n = 0;
    t->cap = 0;
}
