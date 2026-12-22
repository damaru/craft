#include "craft_json.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct JsonW {
    char *buf;
    size_t len;
    size_t cap;
    int pretty;
    uint32_t indent;
    uint32_t depth;
    const void **stack;
    size_t nstack;
    size_t capstack;
    sc_json_err_kind err;
} JsonW;

static int w_ensure(JsonW *w, size_t extra) {
    if (w->len + extra + 1u <= w->cap)
        return 1;
    {
        size_t ncap = w->cap ? w->cap * 2u : 128u;
        char *nb;
        while (ncap < w->len + extra + 1u)
            ncap *= 2u;
        nb = (char *)realloc(w->buf, ncap);
        if (!nb) return 0;
        w->buf = nb;
        w->cap = ncap;
        return 1;
    }
}

static void w_bytes(JsonW *w, const char *s, size_t n) {
    if (!w_ensure(w, n)) return;
    memcpy(w->buf + w->len, s, n);
    w->len += n;
    w->buf[w->len] = '\0';
}

static void w_str(JsonW *w, const char *s) {
    w_bytes(w, s, strlen(s));
}

static void w_ch(JsonW *w, char c) {
    w_bytes(w, &c, 1);
}

static void w_indent(JsonW *w, uint32_t d) {
    uint32_t i, n = d * w->indent;
    for (i = 0; i < n; i++)
        w_ch(w, ' ');
}

static int stack_push(JsonW *w, const void *ptr) {
    size_t i;
    for (i = 0; i < w->nstack; i++) {
        if (w->stack[i] == ptr) {
            w->err = SC_JSON_CYCLE;
            return 0;
        }
    }
    if (w->nstack == w->capstack) {
        size_t ncap = w->capstack ? w->capstack * 2u : 16u;
        const void **ns = (const void **)realloc(w->stack, ncap * sizeof *ns);
        if (!ns) return 0;
        w->stack = ns;
        w->capstack = ncap;
    }
    w->stack[w->nstack++] = ptr;
    return 1;
}

static void w_json_string(JsonW *w, const char *s, size_t n) {
    size_t i = 0;

    w_ch(w, '"');
    while (i < n) {
        uint8_t c = (uint8_t)s[i];
        switch (c) {
        case '"':  w_str(w, "\\\""); i++; break;
        case '\\': w_str(w, "\\\\"); i++; break;
        case '\b': w_str(w, "\\b");  i++; break;
        case '\f': w_str(w, "\\f");  i++; break;
        case '\n': w_str(w, "\\n");  i++; break;
        case '\r': w_str(w, "\\r");  i++; break;
        case '\t': w_str(w, "\\t");  i++; break;
        default:
            if (c < 0x20u) {
                char esc[8];
                snprintf(esc, sizeof esc, "\\u%04x", (unsigned)c);
                w_str(w, esc);
                i++;
            } else if (c < 0x80u) {
                w_ch(w, (char)c);
                i++;
            } else {
                /* Validate UTF-8; replace invalid bytes with \ufffd. */
                size_t need = 0, k;
                uint32_t cp = 0;
                int ok = 1;
                if ((c & 0xE0u) == 0xC0u)      { cp = c & 0x1Fu; need = 2; }
                else if ((c & 0xF0u) == 0xE0u) { cp = c & 0x0Fu; need = 3; }
                else if ((c & 0xF8u) == 0xF0u) { cp = c & 0x07u; need = 4; }
                else ok = 0;
                if (ok && i + need <= n) {
                    for (k = 1; k < need; k++) {
                        uint8_t cc = (uint8_t)s[i + k];
                        if ((cc & 0xC0u) != 0x80u) { ok = 0; break; }
                        cp = (cp << 6) | (cc & 0x3Fu);
                    }
                    if (ok && ((need == 2 && cp < 0x80u) ||
                               (need == 3 && (cp < 0x800u || (cp >= 0xD800u && cp <= 0xDFFFu))) ||
                               (need == 4 && (cp < 0x10000u || cp > 0x10FFFFu))))
                        ok = 0;
                } else {
                    ok = 0;
                }
                if (ok) {
                    w_bytes(w, s + i, need);
                    i += need;
                } else {
                    w_str(w, "\\ufffd");
                    i++;
                }
            }
            break;
        }
    }
    w_ch(w, '"');
}

/* Format finite f64 per spec/lib/json.md §6.2:
 * - -0.0 -> "-0.0"
 * - shortest decimal that round-trips back to exact f64
 * - fixed notation for 1e-6 <= |x| < 1e21, lowercase e without + or leading 0s outside
 * - .0 appended to integral values */
static void w_json_float(JsonW *w, double f) {
    uint64_t u;
    double ax;
    int prec;
    char best[64];

    memcpy(&u, &f, sizeof u);
    if (f == 0.0) {
        if (u & UINT64_C(0x8000000000000000))
            w_str(w, "-0.0");
        else
            w_str(w, "0.0");
        return;
    }

    ax = f < 0.0 ? -f : f;
    best[0] = '\0';

    if (ax >= 1e-6 && ax < 1e21) {
        for (prec = 1; prec <= 17; prec++) {
            char tmp[64];
            char *end = NULL;
            snprintf(tmp, sizeof tmp, "%.*g", prec, f);
            /* If snprintf chose scientific notation inside [1e-6, 1e21), format fixed. */
            if (strchr(tmp, 'e') || strchr(tmp, 'E')) {
                int dp = 0;
                if (ax < 1.0) {
                    double t = ax;
                    while (t < 1.0 && dp < 24) { t *= 10.0; dp++; }
                    dp += prec - 1;
                }
                snprintf(tmp, sizeof tmp, "%.*f", dp, f);
                if (strchr(tmp, '.')) {
                    size_t l = strlen(tmp);
                    while (l > 1 && tmp[l - 1] == '0' && tmp[l - 2] != '.')
                        tmp[--l] = '\0';
                }
            }
            if (strtod(tmp, &end) == f) {
                strcpy(best, tmp);
                break;
            }
        }
        if (!strchr(best, '.') && !strchr(best, 'e'))
            strcat(best, ".0");
    } else {
        for (prec = 1; prec <= 17; prec++) {
            char tmp[64];
            char *end = NULL;
            snprintf(tmp, sizeof tmp, "%.*e", prec - 1, f);
            if (strtod(tmp, &end) == f) {
                /* Strip trailing zeros before 'e' and normalize exponent (no '+', no leading '0'). */
                char *ep = strchr(tmp, 'e');
                if (ep) {
                    char mant[48];
                    size_t ml = (size_t)(ep - tmp);
                    int expv = atoi(ep + 1);
                    memcpy(mant, tmp, ml);
                    mant[ml] = '\0';
                    if (strchr(mant, '.')) {
                        while (ml > 1 && mant[ml - 1] == '0')
                            mant[--ml] = '\0';
                        if (ml > 1 && mant[ml - 1] == '.')
                            mant[--ml] = '\0';
                    }
                    snprintf(best, sizeof best, "%se%d", mant, expv);
                } else {
                    strcpy(best, tmp);
                }
                break;
            }
        }
    }
    w_str(w, best);
}

static int w_value(JsonW *w, sc_dyn v) {
    if (w->depth > 1024) {
        w->err = SC_JSON_CYCLE;
        return 0;
    }
    switch (v.tag) {
    case SC_DYN_NULL:
        w_str(w, "null");
        return 1;
    case SC_DYN_BOOL:
        w_str(w, v.aux ? "true" : "false");
        return 1;
    case SC_DYN_INT: {
        char buf[32];
        snprintf(buf, sizeof buf, "%lld", (long long)v.v.i);
        w_str(w, buf);
        return 1;
    }
    case SC_DYN_FLOAT:
        if (!isfinite(v.v.f)) {
            w->err = SC_JSON_NOT_SERIALIZABLE;
            return 0;
        }
        w_json_float(w, v.v.f);
        return 1;
    case SC_DYN_STR: {
        size_t slen = 0;
        const char *sp = sc_dyn_as_str(v, &slen);
        w_json_string(w, sp, slen);
        return 1;
    }
    case SC_DYN_LIST: {
        const sc_dyn_list_t *l = sc_dyn_as_list(v);
        size_t i, n = sc_dyn_list_len(l);
        if (!stack_push(w, l)) return 0;
        if (n == 0) {
            w_str(w, "[]");
            w->nstack--;
            return 1;
        }
        w_ch(w, '[');
        w->depth++;
        for (i = 0; i < n; i++) {
            if (i > 0) w_ch(w, ',');
            if (w->pretty) { w_ch(w, '\n'); w_indent(w, w->depth); }
            if (!w_value(w, sc_dyn_list_get(l, i))) { w->nstack--; return 0; }
        }
        w->depth--;
        if (w->pretty) { w_ch(w, '\n'); w_indent(w, w->depth); }
        w_ch(w, ']');
        w->nstack--;
        return 1;
    }
    case SC_DYN_MAP: {
        const sc_dyn_map_t *m = sc_dyn_as_map(v);
        size_t i, n = sc_dyn_map_len(m);
        if (!stack_push(w, m)) return 0;
        if (n == 0) {
            w_str(w, "{}");
            w->nstack--;
            return 1;
        }
        w_ch(w, '{');
        w->depth++;
        for (i = 0; i < n; i++) {
            const char *k = NULL;
            size_t klen = 0;
            sc_dyn mv;
            sc_dyn_map_entry_at(m, i, &k, &klen, &mv);
            if (i > 0) w_ch(w, ',');
            if (w->pretty) { w_ch(w, '\n'); w_indent(w, w->depth); }
            w_json_string(w, k, klen);
            w_str(w, w->pretty ? ": " : ":");
            if (!w_value(w, mv)) { w->nstack--; return 0; }
        }
        w->depth--;
        if (w->pretty) { w_ch(w, '\n'); w_indent(w, w->depth); }
        w_ch(w, '}');
        w->nstack--;
        return 1;
    }
    default:
        w->err = SC_JSON_NOT_SERIALIZABLE;
        return 0;
    }
}

int sc_json_write(sc_dyn val, const sc_json_write_opts *opts,
                   char **out_buf, size_t *out_len, sc_json_err *err) {
    JsonW w;
    int ok;

    memset(&w, 0, sizeof w);
    w.pretty = opts != NULL;
    w.indent = opts ? opts->indent : 0u;
    ok = w_value(&w, val);
    free(w.stack);
    if (!ok) {
        if (err) {
            memset(err, 0, sizeof *err);
            err->kind = w.err;
        }
        /* Return any prefix already written so write_into can append it. */
        if (out_buf) *out_buf = w.buf;
        else free(w.buf);
        if (out_len) *out_len = w.len;
        return 0;
    }
    if (!w.buf) {
        w.buf = (char *)malloc(1);
        if (w.buf) w.buf[0] = '\0';
    }
    if (out_buf) *out_buf = w.buf;
    else free(w.buf);
    if (out_len) *out_len = w.len;
    if (err) {
        memset(err, 0, sizeof *err);
        err->kind = SC_JSON_OK;
    }
    return 1;
}

void sc_json_free(void *p) {
    free(p);
}
