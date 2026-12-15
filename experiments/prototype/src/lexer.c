#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "lexer.h"

/* Token rules follow spec/grammar.md section 1 (longest match). Lexical errors carry the E1xx codes
 * of spec/language.md 15.2 in Diag. Reserved words stay TK_ID tokens; is_reserved() names them. */

static const char *const OPS[] = {
    "<<=", ">>=", "...", "..=", "..", "->", "=>", "==", "!=", "<=", ">=", "&&", "||",
    "<<", ">>", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", NULL
};
static const char OPS1[] = "-+*/%<>=!&^|~()[]{};:,.$@?";

static const char *const RESERVED[] = {
    "as", "asm", "break", "const", "continue", "default", "defer", "else", "enum", "extern",
    "false", "fn", "for", "goto", "if", "in", "match", "null", "or", "pub", "quote", "return",
    "scope", "sizeof", "spawn", "start", "static", "struct", "switch", "test", "true", "type",
    "union", "unsafe", "use", "var", "when", "while", NULL
};

int is_reserved(const Tok *t)
{
    if (t->kind != TK_ID)
        return 0;
    for (int i = 0; RESERVED[i]; i++)
        if (strlen(RESERVED[i]) == t->len && memcmp(RESERVED[i], t->p, t->len) == 0)
            return 1;
    return 0;
}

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

static int lex_err(Diag *d, int line, int code, const char *fmt, ...)
{
    va_list ap;

    d->line = line;
    d->code = code;
    va_start(ap, fmt);
    vsnprintf(d->msg, sizeof d->msg, fmt, ap);
    va_end(ap);
    return -1;
}

/* Validates the escape at s[i] == '\\' (grammar.md 1). chr: a character literal, which also takes
   \u{HEX}. Returns the index after it, or 0 with *why set. */
static size_t scan_escape(const char *s, size_t n, size_t i, int chr, const char **why)
{
    char c = i + 1 < n ? s[i + 1] : '\0';

    *why = "invalid escape sequence";
    switch (c) {
    case 'n': case 't': case 'r': case '0': case '\\': case '"': case '\'':
        return i + 2;
    case 'x':
        if (i + 3 < n && is_hex(s[i + 2]) && is_hex(s[i + 3]))
            return i + 4;
        *why = "\\x needs two hex digits";
        return 0;
    case 'u': {
        unsigned long v = 0;
        size_t j = i + 2, k = 0;

        if (!chr)
            return 0;
        if (j >= n || s[j] != '{') {
            *why = "\\u needs '{HEX}'";
            return 0;
        }
        for (j++; j < n && is_hex(s[j]); j++, k++)
            v = k < 8 ? v * 16 + (unsigned long)(is_digit(s[j]) ? s[j] - '0' : (s[j] | 0x20) - 'a' + 10) : v;
        if (j >= n || s[j] != '}' || k == 0) {
            *why = "\\u{...} needs hex digits and a closing '}'";
            return 0;
        }
        if (k > 6 || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) {
            *why = "\\u{...} is not a Unicode scalar value";
            return 0;
        }
        return j + 1;
    }
    default:
        return 0;
    }
}

/* Advances *pos past a string literal starting at *pos; counts newlines. Returns 0, or -1 with d set. */
static int scan_string(const char *s, size_t n, size_t *pos, int *line, Diag *d)
{
    size_t i = *pos + 1;
    int tl = *line;

    while (i < n) {
        if (s[i] == '"') {
            *pos = i + 1;
            return 0;
        }
        if (s[i] == '\\') {
            const char *why;
            size_t e = scan_escape(s, n, i, 0, &why);

            if (!e)
                return lex_err(d, *line, 100, "%s '\\%c' in string literal", why,
                               i + 1 < n && s[i + 1] != '\n' ? s[i + 1] : ' ');
            i = e;
            continue;
        }
        if (s[i] == '\n')
            (*line)++;
        i++;
    }
    return lex_err(d, tl, 100, "unterminated string literal");
}

/* A character literal at *pos: one scalar value or one escape. */
static int scan_char(const char *s, size_t n, size_t *pos, int line, Diag *d)
{
    size_t i = *pos + 1;
    const char *why;

    if (i >= n || s[i] == '\n')
        return lex_err(d, line, 100, "unterminated character literal");
    if (s[i] == '\'')
        return lex_err(d, line, 100, "empty character literal");
    if (s[i] == '\\') {
        i = scan_escape(s, n, i, 1, &why);
        if (!i)
            return lex_err(d, line, 100, "%s in character literal", why);
    } else {
        unsigned char c = (unsigned char)s[i];
        size_t k = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;

        if (!k || i + k > n)
            return lex_err(d, line, 100, "invalid UTF-8 in character literal");
        for (size_t j = 1; j < k; j++)
            if (((unsigned char)s[i + j] & 0xC0) != 0x80)
                return lex_err(d, line, 100, "invalid UTF-8 in character literal");
        i += k;
    }
    if (i >= n || s[i] != '\'')
        return lex_err(d, line, 100, "unterminated character literal (a character literal is one scalar value)");
    *pos = i + 1;
    return 0;
}

static size_t digits(const char *s, size_t n, size_t pos, int (*ok)(char))
{
    while (pos < n && (ok(s[pos]) || s[pos] == '_'))
        pos++;
    return pos;
}

static int is_bin(char c)
{
    return c == '0' || c == '1';
}

static int is_oct(char c)
{
    return c >= '0' && c <= '7';
}

/* Duration suffix at s[pos]: its scale in ms and length, or 0. */
static unsigned long long dur_suffix(const char *s, size_t n, size_t pos, size_t *len)
{
    static const struct {
        const char *sfx;
        unsigned long long mul;
    } tbl[] = {{"ms", 1}, {"s", 1000}, {"m", 60000}, {"h", 3600000}};

    for (int i = 0; i < 4; i++) {
        size_t k = strlen(tbl[i].sfx);

        if (pos + k <= n && memcmp(s + pos, tbl[i].sfx, k) == 0 && (pos + k == n || !is_idchar(s[pos + k]))) {
            *len = k;
            return tbl[i].mul;
        }
    }
    return 0;
}

/* A numeric literal at *pos. after_dot: the previous token is `.`, so the literal is a tuple field
   index and takes neither a fraction, an exponent nor a suffix. */
static int scan_number(const char *s, size_t n, size_t *pos, TokKind *kind, int line, int after_dot, Diag *d)
{
    size_t i = *pos;
    int dec = 0;

    *kind = TK_NUM;
    if (s[i] == '0' && i + 2 < n && !after_dot &&
            ((s[i + 1] == 'x' && is_hex(s[i + 2])) || (s[i + 1] == 'o' && is_oct(s[i + 2])) ||
             (s[i + 1] == 'b' && is_bin(s[i + 2])))) {
        i = digits(s, n, i + 2, s[i + 1] == 'x' ? is_hex : s[i + 1] == 'o' ? is_oct : is_bin);
    } else {
        dec = 1;
        i = digits(s, n, i, is_digit);
        if (!after_dot) {
            if (i + 1 < n && s[i] == '.' && is_digit(s[i + 1])) {
                i = digits(s, n, i + 1, is_digit);
                *kind = TK_FLOAT;
            }
            if (i < n && (s[i] == 'e' || s[i] == 'E')) {
                size_t q = i + 1;

                if (q < n && (s[q] == '+' || s[q] == '-'))
                    q++;
                if (q < n && is_digit(s[q])) {
                    i = digits(s, n, q, is_digit);
                    *kind = TK_FLOAT;
                }
            }
        }
    }
    if (i < n && is_idchar(s[i])) {
        size_t sl;
        unsigned long long mul = dec && *kind == TK_NUM && !after_dot && s[i - 1] != '_' ?
                                 dur_suffix(s, n, i, &sl) : 0;

        if (!mul)
            return lex_err(d, line, 101, "identifier character '%c' directly after a numeric literal "
                           "(SafeC has no literal suffixes; separate them with a space or an operator)", s[i]);
        {
            unsigned long long v = 0;

            for (size_t j = *pos; j < i; j++) {
                unsigned dg;

                if (s[j] == '_')
                    continue;
                dg = (unsigned)(s[j] - '0');
                if (v > (ULLONG_MAX - dg) / 10 || (v * 10 + dg) > ULLONG_MAX / mul)
                    return lex_err(d, line, 102, "duration literal does not fit u64 milliseconds");
                v = v * 10 + dg;
            }
        }
        *kind = TK_DUR;
        i += sl;
    }
    *pos = i;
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
        const Tok *prev = out->n ? &out->v[out->n - 1] : NULL;
        int rc = 0;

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
        if (c == '/' && pos + 1 < n && src[pos + 1] == '*') {
            pos += 2;
            while (pos + 1 < n && !(src[pos] == '*' && src[pos + 1] == '/')) {
                if (src[pos] == '\n')
                    line++;
                pos++;
            }
            if (pos + 1 >= n) {
                lex_err(d, tl, 100, "unterminated block comment");
                toks_free(out);
                return -1;
            }
            pos += 2;
            continue;
        }
        if (is_digit(c)) {
            int after_dot = prev && prev->kind == TK_OP && prev->len == 1 && prev->p[0] == '.';

            rc = scan_number(src, n, &pos, &kind, tl, after_dot, d);
        } else if (c == '"') {
            kind = TK_STR;
            rc = scan_string(src, n, &pos, &line, d);
        } else if (c == '\'') {
            kind = TK_CHAR;
            rc = scan_char(src, n, &pos, tl, d);
        } else if (c == '$' && !(pos + 1 < n && is_idstart(src[pos + 1]))) {
            kind = TK_OP;
            rc = lex_err(d, tl, 103, "'$' must be directly followed by a name ($name splices inside a quote)");
        } else if (c == '@' && !(prev && prev->kind == TK_ID && prev->len == 2 && memcmp(prev->p, "fn", 2) == 0)) {
            kind = TK_OP;
            rc = lex_err(d, tl, 112, "'@' is only valid in 'fn @name' (the deprecated alias for 'comptime fn name')");
        } else if ((k = match_op(src, pos, n)) > 0) {
            kind = TK_OP;
            pos += k;
        } else if (is_idstart(c)) {
            kind = TK_ID;
            while (pos < n && is_idchar(src[pos]))
                pos++;
        } else {
            bad_char(d, line, (unsigned char)c);
            rc = -1;
            kind = TK_OP;
        }
        if (rc != 0) {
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
