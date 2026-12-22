#include "craft_json.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct JsonP {
    const uint8_t *buf;
    size_t len;
    size_t pos;
    size_t line;
    size_t col;
    uint32_t depth;
    uint32_t max_depth;
    sc_json_int_overflow int_ovf;
    sc_json_err err;
} JsonP;

static int fail(JsonP *p, sc_json_err_kind k, size_t off, size_t line, size_t col) {
    if (p->err.kind == SC_JSON_OK) {
        p->err.kind = k;
        p->err.offset = off;
        p->err.line = line;
        p->err.col = col;
    }
    return 0;
}

static int fail_here(JsonP *p, sc_json_err_kind k) {
    return fail(p, k, p->pos, p->line, p->col);
}

static void advance(JsonP *p) {
    if (p->pos < p->len) {
        if (p->buf[p->pos] == '\n') {
            p->line++;
            p->col = 1;
        } else {
            p->col++;
        }
        p->pos++;
    }
}

static void skip_ws(JsonP *p) {
    while (p->pos < p->len) {
        uint8_t c = p->buf[p->pos];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
            advance(p);
        else
            break;
    }
}

static int hex_val(uint8_t c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int buf_push(char **b, size_t *n, size_t *cap, char ch) {
    if (*n + 1u >= *cap) {
        size_t ncap = *cap ? *cap * 2u : 64u;
        char *nb = (char *)realloc(*b, ncap);
        if (!nb) return 0;
        *b = nb;
        *cap = ncap;
    }
    (*b)[(*n)++] = ch;
    return 1;
}

static int emit_utf8(char **b, size_t *n, size_t *cap, uint32_t cp) {
    if (cp <= 0x7Fu) {
        return buf_push(b, n, cap, (char)cp);
    } else if (cp <= 0x7FFu) {
        return buf_push(b, n, cap, (char)(0xC0u | (cp >> 6))) &&
               buf_push(b, n, cap, (char)(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0xFFFFu) {
        return buf_push(b, n, cap, (char)(0xE0u | (cp >> 12))) &&
               buf_push(b, n, cap, (char)(0x80u | ((cp >> 6) & 0x3Fu))) &&
               buf_push(b, n, cap, (char)(0x80u | (cp & 0x3Fu)));
    } else {
        return buf_push(b, n, cap, (char)(0xF0u | (cp >> 18))) &&
               buf_push(b, n, cap, (char)(0x80u | ((cp >> 12) & 0x3Fu))) &&
               buf_push(b, n, cap, (char)(0x80u | ((cp >> 6) & 0x3Fu))) &&
               buf_push(b, n, cap, (char)(0x80u | (cp & 0x3Fu)));
    }
}

static int parse_u4(JsonP *p, uint32_t *out) {
    uint32_t v = 0;
    int i;

    for (i = 0; i < 4; i++) {
        int d;
        if (p->pos >= p->len)
            return fail_here(p, SC_JSON_UNEXPECTED_EOF);
        d = hex_val(p->buf[p->pos]);
        if (d < 0)
            return fail_here(p, SC_JSON_BAD_ESCAPE);
        v = (v << 4) | (uint32_t)d;
        advance(p);
    }
    *out = v;
    return 1;
}

static int parse_string_raw(JsonP *p, char **out_s, size_t *out_len) {
    char *b = NULL;
    size_t n = 0, cap = 0;

    if (p->pos >= p->len || p->buf[p->pos] != '"')
        return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
    advance(p);

    while (p->pos < p->len) {
        uint8_t c = p->buf[p->pos];
        if (c == '"') {
            advance(p);
            if (!b) {
                b = (char *)malloc(1);
                if (!b) return fail_here(p, SC_JSON_UNEXPECTED_EOF);
            }
            b[n] = '\0';
            *out_s = b;
            *out_len = n;
            return 1;
        }
        if (c < 0x20u) {
            free(b);
            return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
        }
        if (c == '\\') {
            size_t eoff = p->pos, eline = p->line, ecol = p->col;
            advance(p);
            if (p->pos >= p->len) { free(b); return fail_here(p, SC_JSON_UNEXPECTED_EOF); }
            c = p->buf[p->pos];
            advance(p);
            switch (c) {
            case '"':  buf_push(&b, &n, &cap, '"');  break;
            case '\\': buf_push(&b, &n, &cap, '\\'); break;
            case '/':  buf_push(&b, &n, &cap, '/');  break;
            case 'b':  buf_push(&b, &n, &cap, '\b'); break;
            case 'f':  buf_push(&b, &n, &cap, '\f'); break;
            case 'n':  buf_push(&b, &n, &cap, '\n'); break;
            case 'r':  buf_push(&b, &n, &cap, '\r'); break;
            case 't':  buf_push(&b, &n, &cap, '\t'); break;
            case 'u': {
                uint32_t cp = 0;
                if (!parse_u4(p, &cp)) { free(b); return 0; }
                if (cp >= 0xDC00u && cp <= 0xDFFFu) {
                    free(b);
                    return fail(p, SC_JSON_BAD_SURROGATE, eoff, eline, ecol);
                }
                if (cp >= 0xD800u && cp <= 0xDBFFu) {
                    uint32_t lo = 0;
                    if (p->pos + 2u > p->len || p->buf[p->pos] != '\\' || p->buf[p->pos + 1u] != 'u') {
                        free(b);
                        return fail(p, SC_JSON_BAD_SURROGATE, eoff, eline, ecol);
                    }
                    advance(p); advance(p);
                    if (!parse_u4(p, &lo)) { free(b); return 0; }
                    if (lo < 0xDC00u || lo > 0xDFFFu) {
                        free(b);
                        return fail(p, SC_JSON_BAD_SURROGATE, eoff, eline, ecol);
                    }
                    cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
                }
                emit_utf8(&b, &n, &cap, cp);
                break;
            }
            default:
                free(b);
                return fail(p, SC_JSON_BAD_ESCAPE, eoff, eline, ecol);
            }
        } else if (c < 0x80u) {
            buf_push(&b, &n, &cap, (char)c);
            advance(p);
        } else {
            /* Validate multi-byte UTF-8 sequence. */
            size_t uoff = p->pos, uline = p->line, ucol = p->col;
            uint32_t cp = 0;
            size_t need = 0, k;
            if ((c & 0xE0u) == 0xC0u)      { cp = c & 0x1Fu; need = 2; }
            else if ((c & 0xF0u) == 0xE0u) { cp = c & 0x0Fu; need = 3; }
            else if ((c & 0xF8u) == 0xF0u) { cp = c & 0x07u; need = 4; }
            else { free(b); return fail(p, SC_JSON_BAD_UTF8, uoff, uline, ucol); }
            if (p->pos + need > p->len) {
                free(b);
                return fail(p, SC_JSON_BAD_UTF8, uoff, uline, ucol);
            }
            for (k = 1; k < need; k++) {
                uint8_t cc = p->buf[p->pos + k];
                if ((cc & 0xC0u) != 0x80u) {
                    free(b);
                    return fail(p, SC_JSON_BAD_UTF8, uoff, uline, ucol);
                }
                cp = (cp << 6) | (cc & 0x3Fu);
            }
            if ((need == 2 && cp < 0x80u) ||
                (need == 3 && (cp < 0x800u || (cp >= 0xD800u && cp <= 0xDFFFu))) ||
                (need == 4 && (cp < 0x10000u || cp > 0x10FFFFu))) {
                free(b);
                return fail(p, SC_JSON_BAD_UTF8, uoff, uline, ucol);
            }
            for (k = 0; k < need; k++) {
                buf_push(&b, &n, &cap, (char)p->buf[p->pos]);
                advance(p);
            }
        }
    }
    free(b);
    return fail_here(p, SC_JSON_UNEXPECTED_EOF);
}

static int parse_number(JsonP *p, sc_dyn *out) {
    size_t start = p->pos, sline = p->line, scol = p->col;
    int neg = 0, is_float = 0;

    if (p->pos < p->len && p->buf[p->pos] == '-') {
        neg = 1;
        advance(p);
    }
    if (p->pos >= p->len || p->buf[p->pos] < '0' || p->buf[p->pos] > '9')
        return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
    if (p->buf[p->pos] == '0') {
        advance(p);
        if (p->pos < p->len && p->buf[p->pos] >= '0' && p->buf[p->pos] <= '9')
            return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
    } else {
        while (p->pos < p->len && p->buf[p->pos] >= '0' && p->buf[p->pos] <= '9')
            advance(p);
    }
    if (p->pos < p->len && p->buf[p->pos] == '.') {
        is_float = 1;
        advance(p);
        if (p->pos >= p->len || p->buf[p->pos] < '0' || p->buf[p->pos] > '9')
            return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
        while (p->pos < p->len && p->buf[p->pos] >= '0' && p->buf[p->pos] <= '9')
            advance(p);
    }
    if (p->pos < p->len && (p->buf[p->pos] == 'e' || p->buf[p->pos] == 'E')) {
        is_float = 1;
        advance(p);
        if (p->pos < p->len && (p->buf[p->pos] == '+' || p->buf[p->pos] == '-'))
            advance(p);
        if (p->pos >= p->len || p->buf[p->pos] < '0' || p->buf[p->pos] > '9')
            return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
        while (p->pos < p->len && p->buf[p->pos] >= '0' && p->buf[p->pos] <= '9')
            advance(p);
    }

    if (!is_float) {
        /* Parse exact int64_t (handling INT64_MIN cleanly). */
        uint64_t acc = 0;
        uint64_t limit = neg ? (UINT64_C(9223372036854775808)) : (UINT64_C(9223372036854775807));
        int ovf = 0;
        size_t i = start + (neg ? 1u : 0u);
        for (; i < p->pos; i++) {
            uint64_t d = (uint64_t)(p->buf[i] - '0');
            if (acc > (limit - d) / 10u) {
                ovf = 1;
                break;
            }
            acc = acc * 10u + d;
        }
        if (!ovf) {
            int64_t v = neg ? (acc == UINT64_C(9223372036854775808) ? INT64_MIN : -(int64_t)acc)
                            : (int64_t)acc;
            *out = sc_dyn_from_int(v);
            return 1;
        }
        if (p->int_ovf == SC_JSON_OVERFLOW_ERROR)
            return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
    }

    /* Float parse (or overflowing integer promoted to float). */
    {
        size_t n = p->pos - start;
        char stack_b[128];
        char *tmp = (n + 1u <= sizeof stack_b) ? stack_b : (char *)malloc(n + 1u);
        char *end = NULL;
        double dv;

        if (!tmp) return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
        memcpy(tmp, p->buf + start, n);
        tmp[n] = '\0';
        errno = 0;
        dv = strtod(tmp, &end);
        if (tmp != stack_b) free(tmp);
        if (!isfinite(dv))
            return fail(p, SC_JSON_BAD_NUMBER, start, sline, scol);
        *out = sc_dyn_from_float(dv);
        return 1;
    }
}

static int parse_value(JsonP *p, sc_dyn *out);

static int parse_array(JsonP *p, sc_dyn *out) {
    sc_dyn list;
    sc_dyn_list_t *lp;

    if (p->depth >= p->max_depth)
        return fail_here(p, SC_JSON_TOO_DEEP);
    p->depth++;
    advance(p); /* '[' */
    list = sc_dyn_list_new();
    lp = sc_dyn_as_list(list);
    skip_ws(p);
    if (p->pos < p->len && p->buf[p->pos] == ']') {
        advance(p);
        p->depth--;
        *out = list;
        return 1;
    }
    for (;;) {
        sc_dyn el;
        skip_ws(p);
        if (p->pos >= p->len)
            return fail_here(p, SC_JSON_UNEXPECTED_EOF);
        if (!parse_value(p, &el))
            return 0;
        sc_dyn_list_push(lp, el);
        skip_ws(p);
        if (p->pos >= p->len)
            return fail_here(p, SC_JSON_UNEXPECTED_EOF);
        if (p->buf[p->pos] == ',') {
            advance(p);
            continue;
        }
        if (p->buf[p->pos] == ']') {
            advance(p);
            p->depth--;
            *out = list;
            return 1;
        }
        return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
    }
}

static int parse_object(JsonP *p, sc_dyn *out) {
    sc_dyn map;
    sc_dyn_map_t *mp;

    if (p->depth >= p->max_depth)
        return fail_here(p, SC_JSON_TOO_DEEP);
    p->depth++;
    advance(p); /* '{' */
    map = sc_dyn_map_new();
    mp = sc_dyn_as_map(map);
    skip_ws(p);
    if (p->pos < p->len && p->buf[p->pos] == '}') {
        advance(p);
        p->depth--;
        *out = map;
        return 1;
    }
    for (;;) {
        char *k = NULL;
        size_t klen = 0;
        sc_dyn val;

        skip_ws(p);
        if (p->pos >= p->len)
            return fail_here(p, SC_JSON_UNEXPECTED_EOF);
        if (p->buf[p->pos] != '"')
            return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
        if (!parse_string_raw(p, &k, &klen))
            return 0;
        skip_ws(p);
        if (p->pos >= p->len) { free(k); return fail_here(p, SC_JSON_UNEXPECTED_EOF); }
        if (p->buf[p->pos] != ':') { free(k); return fail_here(p, SC_JSON_UNEXPECTED_CHAR); }
        advance(p);
        skip_ws(p);
        if (p->pos >= p->len) { free(k); return fail_here(p, SC_JSON_UNEXPECTED_EOF); }
        if (!parse_value(p, &val)) { free(k); return 0; }
        sc_dyn_map_set_str(mp, k, klen, val);
        free(k);
        skip_ws(p);
        if (p->pos >= p->len)
            return fail_here(p, SC_JSON_UNEXPECTED_EOF);
        if (p->buf[p->pos] == ',') {
            advance(p);
            continue;
        }
        if (p->buf[p->pos] == '}') {
            advance(p);
            p->depth--;
            *out = map;
            return 1;
        }
        return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
    }
}

static int match_kw(JsonP *p, const char *kw) {
    size_t n = strlen(kw), i;
    if (p->pos + n > p->len)
        return fail_here(p, SC_JSON_UNEXPECTED_EOF);
    if (memcmp(p->buf + p->pos, kw, n) != 0)
        return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
    for (i = 0; i < n; i++)
        advance(p);
    return 1;
}

static int parse_value(JsonP *p, sc_dyn *out) {
    uint8_t c;

    skip_ws(p);
    if (p->pos >= p->len)
        return fail_here(p, SC_JSON_UNEXPECTED_EOF);
    c = p->buf[p->pos];
    if (c == 'n') {
        if (!match_kw(p, "null")) return 0;
        *out = sc_dyn_null();
        return 1;
    }
    if (c == 't') {
        if (!match_kw(p, "true")) return 0;
        *out = sc_dyn_bool(1);
        return 1;
    }
    if (c == 'f') {
        if (!match_kw(p, "false")) return 0;
        *out = sc_dyn_bool(0);
        return 1;
    }
    if (c == '"') {
        char *s = NULL;
        size_t slen = 0;
        if (!parse_string_raw(p, &s, &slen)) return 0;
        *out = sc_dyn_str_copy(s, slen);
        free(s);
        return 1;
    }
    if (c == '[')
        return parse_array(p, out);
    if (c == '{')
        return parse_object(p, out);
    if (c == '-' || (c >= '0' && c <= '9'))
        return parse_number(p, out);
    if ((c == '+' || c == '.') && p->pos + 1u < p->len &&
        p->buf[p->pos + 1u] >= '0' && p->buf[p->pos + 1u] <= '9')
        return fail_here(p, SC_JSON_BAD_NUMBER);
    return fail_here(p, SC_JSON_UNEXPECTED_CHAR);
}

int sc_json_parse(const uint8_t *buf, size_t len, const sc_json_parse_opts *opts,
                   sc_dyn *out, sc_json_err *err) {
    JsonP p;
    sc_dyn val;

    memset(&p, 0, sizeof p);
    p.buf = buf;
    p.len = len;
    p.line = 1;
    p.col = 1;
    p.max_depth = (opts && opts->max_depth > 0) ? opts->max_depth : 1u;
    if (!opts)
        p.max_depth = 128u;
    p.int_ovf = opts ? opts->int_overflow : SC_JSON_OVERFLOW_FLOAT;

    skip_ws(&p);
    if (p.pos >= p.len) {
        fail_here(&p, SC_JSON_UNEXPECTED_EOF);
        if (err) *err = p.err;
        return 0;
    }
    if (!parse_value(&p, &val)) {
        if (err) *err = p.err;
        return 0;
    }
    skip_ws(&p);
    if (p.pos < p.len) {
        fail_here(&p, SC_JSON_TRAILING_DATA);
        if (err) *err = p.err;
        return 0;
    }
    if (out) *out = val;
    if (err) {
        memset(err, 0, sizeof *err);
        err->kind = SC_JSON_OK;
    }
    return 1;
}
