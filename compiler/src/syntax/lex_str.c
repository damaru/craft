#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "lex_priv.h"
#include "strbuf.h"

static void put_utf8(Sb *b, unsigned cp) {
    if (cp < 0x80) {
        sb_putc(b, (char)cp);
    } else if (cp < 0x800) {
        sb_putc(b, (char)(0xc0 | (cp >> 6)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    } else if (cp < 0x10000) {
        sb_putc(b, (char)(0xe0 | (cp >> 12)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3f)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    } else {
        sb_putc(b, (char)(0xf0 | (cp >> 18)));
        sb_putc(b, (char)(0x80 | ((cp >> 12) & 0x3f)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3f)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    }
}

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* i points at the backslash; advances past the whole escape. *byte is set
 * for `\xHH`, which names one byte and not one scalar value: a str holds
 * bytes (§4.4, Q14), so `\xff` is the byte 0xff and must not be re-encoded
 * through the UTF-8 writer as U+00FF (SY-typeck). */
static int escape(LexCtx *c, size_t *i, unsigned *out, int unicode_ok, int *byte) {
    const char *t = c->text;
    size_t len = c->len, at = *i;
    char e;

    *byte = 0;
    *i += 1;
    if (*i >= len) {
        lex_err(c, E_100, at, "unterminated escape");
        return 0;
    }
    e = t[(*i)++];
    switch (e) {
    case 'n': *out = '\n'; return 1;
    case 't': *out = '\t'; return 1;
    case 'r': *out = '\r'; return 1;
    case '0': *out = 0; return 1;
    case '\\': *out = '\\'; return 1;
    case '"': *out = '"'; return 1;
    case '\'': *out = '\''; return 1;
    case 'x': {
        int hi, lo;

        if (*i + 1 >= len || (hi = hexval((unsigned char)t[*i])) < 0 ||
            (lo = hexval((unsigned char)t[*i + 1])) < 0) {
            lex_err(c, E_100, at, "invalid \\x escape");
            return 0;
        }
        *i += 2;
        *out = (unsigned)(hi * 16 + lo);
        *byte = 1;
        return 1;
    }
    case 'u': {
        unsigned cp = 0;
        size_t k = *i;
        size_t ndigits = 0;

        if (!unicode_ok) {
            lex_err(c, E_100, at, "\\u{...} is only valid in a character literal");
            return 0;
        }

        if (k >= len || t[k] != '{') {
            lex_err(c, E_100, at, "invalid \\u escape");
            return 0;
        }
        k++;
        while (k < len && t[k] != '}') {
            int d = hexval((unsigned char)t[k]);
            if (d < 0 || cp > 0x10ffff) {
                lex_err(c, E_100, at, "invalid \\u escape");
                return 0;
            }
            cp = cp * 16 + (unsigned)d;
            ndigits++;
            k++;
        }
        /* `\u{}` (no digits) decoded to U+0000 before (SY-sema); the form names
           one scalar value, so it needs 1 to 6 hex digits. */
        if (ndigits == 0 || ndigits > 6 || k >= len || t[k] != '}' || cp > 0x10ffff ||
            (cp >= 0xd800 && cp <= 0xdfff)) {
            lex_err(c, E_100, at, "invalid \\u escape");
            return 0;
        }
        *i = k + 1;
        *out = cp;
        return 1;
    }
    default:
        lex_err(c, E_100, at, "unknown escape");
        return 0;
    }
}

size_t lex_string(LexCtx *c, size_t i) {
    const char *t = c->text;
    size_t len = c->len, start = i;
    Sb b;
    Token *tok;

    sb_init(&b);
    i++;
    while (i < len && t[i] != '"') {
        unsigned cp;
        int byte;

        if (t[i] == '\n')
            break;
        if (t[i] == '\\') {
            if (escape(c, &i, &cp, 0, &byte)) {
                if (byte)
                    sb_putc(&b, (char)(unsigned char)cp);
                else
                    put_utf8(&b, cp);
            }
            continue;
        }
        if ((unsigned char)t[i] >= 0x80) {
            size_t u = lex_utf8((const unsigned char *)t + i, len - i);

            if (u == 0) {
                lex_err(c, E_100, i, "invalid UTF-8 in string");
                i++;
                continue;
            }
            for (size_t k = 0; k < u; k++)
                sb_putc(&b, t[i + k]);
            i += u;
            continue;
        }
        sb_putc(&b, t[i++]);
    }
    if (i >= len || t[i] != '"') {
        lex_err(c, E_100, start, "unterminated string");
    } else {
        i++;
    }
    tok = lex_push(c, TK_STRING, start, i);
    tok->sym = intern(ast_interner(c->ast), sb_str(&b), sb_len(&b));
    sb_free(&b);
    return i;
}

size_t lex_char(LexCtx *c, size_t i) {
    const char *t = c->text;
    size_t len = c->len, start = i;
    unsigned cp = 0;
    int n = 0;
    bool bad = false;

    i++;
    while (i < len && t[i] != '\'') {
        unsigned e;
        int byte;

        if (t[i] == '\n')
            break;
        if (t[i] == '\\') {
            if (!escape(c, &i, &e, 1, &byte)) {
                while (i < len && t[i] != '\'' && t[i] != '\n')
                    i++;
                bad = true;
                break;
            }
            cp = e;
        } else if ((unsigned char)t[i] >= 0x80) {
            size_t u = lex_utf8((const unsigned char *)t + i, len - i);
            unsigned v = 0;

            if (u == 0) {
                lex_err(c, E_100, i, "invalid UTF-8 in character literal");
                i++;
            } else {
                v = (unsigned char)t[i] & (u == 2 ? 0x1f : u == 3 ? 0x0f : 0x07);
                for (size_t k = 1; k < u; k++)
                    v = (v << 6) | ((unsigned char)t[i + k] & 0x3f);
                i += u;
            }
            cp = v;
        } else {
            cp = (unsigned char)t[i++];
        }
        n++;
        if (n > 1) {
            lex_err(c, E_100, start, "character literal holds more than one character");
            bad = true;
            break;
        }
    }
    if (!bad && n == 0)
        lex_err(c, E_100, start, "empty character literal");
    if (!bad) {
        if (i >= len || t[i] != '\'') {
            lex_err(c, E_100, start, "unterminated character literal");
            if (i < len && t[i] == '\n')
                i++;
        } else {
            i++;
        }
    } else {
        while (i < len && t[i] != '\'' && t[i] != '\n')
            i++;
        if (i < len && t[i] == '\'')
            i++;
    }
    {
        Token *tok = lex_push(c, TK_CHAR, start, i);

        tok->val = cp;
        return i;
    }
}

size_t lex_raw(LexCtx *c, size_t i) {
    const char *t = c->text;
    size_t len = c->len, start = i;
    size_t hashes = 0, k;
    Sb b;
    Token *tok;

    i++;
    while (i < len && t[i] == '#') {
        hashes++;
        i++;
    }
    if (i >= len || t[i] != '"') {
        lex_err(c, E_115, start, "raw string marker without a quote");
        return i;
    }
    i++;
    sb_init(&b);
    for (;;) {
        if (i >= len) {
            lex_err(c, E_115, start, "unterminated raw string");
            break;
        }
        if (t[i] == '"') {
            size_t h = 0;

            while (i + 1 + h < len && t[i + 1 + h] == '#')
                h++;
            if (h == hashes) {
                i += 1 + hashes;
                break;
            }
        }
        if ((unsigned char)t[i] >= 0x80) {
            size_t u = lex_utf8((const unsigned char *)t + i, len - i);

            if (u == 0) {
                lex_err(c, E_100, i, "invalid UTF-8 in raw string");
                i++;
                continue;
            }
            for (size_t k = 0; k < u; k++)
                sb_putc(&b, t[i + k]);
            i += u;
            continue;
        }
        if (t[i] == '\r') {
            sb_putc(&b, '\n');
            i++;
            if (i < len && t[i] == '\n')
                i++;
            continue;
        }
        sb_putc(&b, t[i++]);
    }
    tok = lex_push(c, TK_STRING, start, i);
    tok->sym = intern(ast_interner(c->ast), sb_str(&b), sb_len(&b));
    tok->flags |= TF_RAW;
    sb_free(&b);
    (void)k;
    return i;
}


/* Skip one string/char literal or nested f-string while scanning the
   expression part of an f-string. Returns the offset after it. */
static size_t fskip_string(const char *t, size_t len, size_t i) {
    char q = t[i++];

    while (i < len) {
        if (t[i] == '\\') {
            i += (i + 1 < len) ? 2 : 1;
            continue;
        }
        if (t[i] == q) {
            i++;
            break;
        }
        i++;
    }
    return i;
}

static size_t fskip_raw_string(const char *t, size_t len, size_t i) {
    size_t hashes = 0;

    i++;
    while (i < len && t[i] == '#') {
        hashes++;
        i++;
    }
    if (i >= len || t[i] != '"')
        return i;
    i++;
    while (i < len) {
        if (t[i] == '"') {
            size_t h = 0;

            while (i + 1 + h < len && t[i + 1 + h] == '#')
                h++;
            if (h == hashes)
                return i + 1 + hashes;
        }
        i++;
    }
    return i;
}

static size_t fskip_fstring(const char *t, size_t len, size_t i);

static size_t fskip_expr(const char *t, size_t len, size_t i) {
    int depth = 1;

    while (i < len && depth > 0) {
        char c = t[i];

        if (c == '"' || c == '\'') {
            i = fskip_string(t, len, i);
            continue;
        }
        if (c == 'r' && i + 1 < len && (t[i + 1] == '"' || t[i + 1] == '#')) {
            i = fskip_raw_string(t, len, i);
            continue;
        }
        if (c == 'f' && i + 1 < len && t[i + 1] == '"') {
            i = fskip_fstring(t, len, i);
            continue;
        }
        if (c == 'r' && i + 1 < len && t[i + 1] == 'f' &&
            i + 2 < len && t[i + 2] == '"') {
            i = fskip_fstring(t, len, i);
            continue;
        }
        if (c == '{') {
            depth++;
            i++;
            continue;
        }
        if (c == '}') {
            depth--;
            i++;
            continue;
        }
        i++;
    }
    return i;
}

static size_t fskip_fstring(const char *t, size_t len, size_t i) {
    bool raw = false;

    if (t[i] == 'r' || t[i] == 'f') {
        if (t[i + 1] == 'f' || t[i + 1] == 'r') {
            raw = true;
            i += 2;
        } else {
            i++;
        }
    }
    if (i >= len || t[i] != '"')
        return i;
    i++;
    while (i < len) {
        if (t[i] == '"') {
            i++;
            break;
        }
        if (!raw && t[i] == '\\') {
            if (i + 1 < len && t[i + 1] == 'u' && i + 2 < len && t[i + 2] == '{') {
                i += 3;
                while (i < len && t[i] != '}')
                    i++;
                if (i < len)
                    i++;
            } else {
                i += (i + 1 < len) ? 2 : 1;
            }
            continue;
        }
        if (t[i] == '{') {
            if (i + 1 < len && t[i + 1] == '{') {
                i += 2;
                continue;
            }
            i++;
            i = fskip_expr(t, len, i);
            continue;
        }
        if (t[i] == '}' && i + 1 < len && t[i + 1] == '}') {
            i += 2;
            continue;
        }
        if ((unsigned char)t[i] >= 0x80) {
            size_t u = lex_utf8((const unsigned char *)t + i, len - i);

            i += u ? u : 1;
            continue;
        }
        i++;
    }
    return i;
}

size_t lex_fstring(LexCtx *c, size_t i) {
    const char *t = c->text;
    size_t len = c->len, start = i;
    bool raw = false;
    Token *tok;

    if (t[i] == 'r' || t[i] == 'f') {
        if (i + 1 < len && (t[i + 1] == 'f' || t[i + 1] == 'r')) {
            raw = true;
            i += 2;
        } else {
            i++;
        }
    }
    if (i >= len || t[i] != '"') {
        lex_err(c, E_115, start, "f-string marker without a quote");
        return i;
    }
    i++;
    for (;;) {
        if (i >= len) {
            lex_err(c, E_100, start, "unterminated f-string");
            break;
        }
        if (t[i] == '"') {
            i++;
            break;
        }
        if (!raw && t[i] == '\\') {
            if (i + 1 < len && t[i + 1] == 'u' && i + 2 < len && t[i + 2] == '{') {
                i += 3;
                while (i < len && t[i] != '}')
                    i++;
                if (i < len)
                    i++;
            } else {
                i += (i + 1 < len) ? 2 : 1;
            }
            continue;
        }
        if (t[i] == '{') {
            if (i + 1 < len && t[i + 1] == '{') {
                i += 2;
                continue;
            }
            i++;
            i = fskip_expr(t, len, i);
            continue;
        }
        if (t[i] == '}' && i + 1 < len && t[i + 1] == '}') {
            i += 2;
            continue;
        }
        if ((unsigned char)t[i] >= 0x80) {
            size_t u = lex_utf8((const unsigned char *)t + i, len - i);

            if (u == 0)
                lex_err(c, E_100, i, "invalid UTF-8 in f-string");
            i += u ? u : 1;
            continue;
        }
        i++;
    }
    tok = lex_push(c, TK_FSTRING, start, i);
    if (raw)
        tok->flags |= TF_RAW;
    return i;
}
