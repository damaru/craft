#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "lex_priv.h"

static int ident_cont(unsigned char c) {
    return isalnum(c) || c == '_';
}

static char *strip_underscores(const char *s, size_t n) {
    char *out = xmalloc(n + 1);
    size_t w = 0;

    for (size_t i = 0; i < n; i++)
        if (s[i] != '_')
            out[w++] = s[i];
    out[w] = 0;
    return out;
}

static int mul_overflow(uint64_t v, uint64_t m, uint64_t *out) {
    if (m && v > UINT64_MAX / m)
        return 1;
    *out = v * m;
    return 0;
}

static void set_text(LexCtx *c, Token *tok, const char *text, size_t n) {
    char *s = strip_underscores(text, n);

    tok->sym = intern(ast_interner(c->ast), s, strlen(s));
    free(s);
}

size_t lex_number(LexCtx *c, size_t i) {
    const char *t = c->text;
    size_t len = c->len, start = i, j = i;
    uint64_t val = 0;
    int overflow = 0, is_float = 0, base = 10;

    if (t[j] == '0' && j + 1 < len &&
        (t[j + 1] == 'x' || t[j + 1] == 'X' || t[j + 1] == 'b' || t[j + 1] == 'B' ||
         t[j + 1] == 'o' || t[j + 1] == 'O')) {
        if (t[j + 1] == 'x' || t[j + 1] == 'X')
            base = 16;
        else if (t[j + 1] == 'b' || t[j + 1] == 'B')
            base = 2;
        else
            base = 8;
        j += 2;
        {
            size_t ndigits = 0;

            while (j < len && (isxdigit((unsigned char)t[j]) || t[j] == '_')) {
                if (t[j] != '_') {
                    unsigned dv = isdigit((unsigned char)t[j])
                                      ? (unsigned)(t[j] - '0')
                                      : (unsigned)(tolower((unsigned char)t[j]) - 'a' + 10);

                    if ((int)dv >= base)
                        break;
                    if (val > (UINT64_MAX - dv) / (unsigned)base)
                        overflow = 1;
                    else
                        val = val * (unsigned)base + dv;
                    ndigits++;
                }
                j++;
            }
            /* A base prefix needs a digit, not only separators: `0x_` used to
               be accepted as the value 0 (SY-sema). */
            if (ndigits == 0)
                lex_err(c, E_100, start, "numeric literal needs at least one digit");
        }
    } else {
        while (j < len && (isdigit((unsigned char)t[j]) || t[j] == '_')) {
            if (t[j] != '_') {
                unsigned dv = (unsigned)(t[j] - '0');
                if (val > (UINT64_MAX - dv) / 10)
                    overflow = 1;
                else
                    val = val * 10 + dv;
            }
            j++;
        }
        if (j + 1 < len && t[j] == '.' && isdigit((unsigned char)t[j + 1]) &&
            !(start > 0 && t[start - 1] == '.')) {
            is_float = 1;
            j++;
            while (j < len && (isdigit((unsigned char)t[j]) || t[j] == '_'))
                j++;
        }
        if (j < len && (t[j] == 'e' || t[j] == 'E')) {
            size_t k = j + 1;
            if (k < len && (t[k] == '+' || t[k] == '-'))
                k++;
            if (k < len && isdigit((unsigned char)t[k])) {
                is_float = 1;
                j = k;
                while (j < len && isdigit((unsigned char)t[j]))
                    j++;
            }
        }
    }

    if (is_float) {
        Token *tok;

        if (j < len && ident_cont((unsigned char)t[j]))
            lex_err(c, E_101, start, "identifier character after a float literal");
        tok = lex_push(c, TK_FLOAT, start, j);
        set_text(c, tok, t + start, j - start);
        return j;
    }

    if (base == 10) {
        static const struct { const char *s; uint64_t mul; } units[] = {
            { "ms", 1 }, { "s", 1000 }, { "m", 60000 }, { "h", 3600000 }
        };

        for (size_t u = 0; u < sizeof units / sizeof units[0]; u++) {
            size_t ul = strlen(units[u].s);

            /* The suffix must end the token: `10sec` is the number 10 followed
               by an identifier, not the duration `10s` and the identifier `ec`
               (SY-parser). Without the boundary test the memcmp matched a prefix
               of any longer word and the parser reported the wreckage. */
            if (j + ul <= len && memcmp(t + j, units[u].s, ul) == 0 &&
                !(j + ul < len && ident_cont((unsigned char)t[j + ul]))) {
                uint64_t v;

                if (!mul_overflow(val, units[u].mul, &v)) {
                    Token *tok = lex_push(c, TK_DURATION, start, j + ul);
                    tok->val = v;
                    return j + ul;
                }
                lex_err(c, E_102, start, "duration literal does not fit u64 milliseconds");
                j += ul;
                lex_push(c, TK_DURATION, start, j);
                return j;
            }
        }
    }

    {
        Token *tok;

        if (j < len && ident_cont((unsigned char)t[j])) {
            lex_err(c, E_101, start, "identifier character after a numeric literal");
            while (j < len && ident_cont((unsigned char)t[j]))
                j++;
        }
        tok = lex_push(c, TK_INT, start, j);
        set_text(c, tok, t + start, j - start);
        tok->val = overflow ? UINT64_MAX : val;
        if (overflow)
            tok->flags |= TF_BIGINT;
        return j;
    }
}
