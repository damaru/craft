#include "tools/jsonval.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *s;
    size_t n, i;
} JP;

static void jskip(JP *p) {
    while (p->i < p->n && (p->s[p->i] == ' ' || p->s[p->i] == '\t' ||
                           p->s[p->i] == '\n' || p->s[p->i] == '\r'))
        p->i++;
}

static void put_utf8(char **out, size_t *cap, size_t *n, unsigned cp) {
    if (*n + 5 >= *cap) {
        *cap = *cap ? *cap * 2 : 32;
        *out = xrealloc(*out, *cap);
    }
    if (cp < 0x80) {
        (*out)[(*n)++] = (char)cp;
    } else if (cp < 0x800) {
        (*out)[(*n)++] = (char)(0xc0 | (cp >> 6));
        (*out)[(*n)++] = (char)(0x80 | (cp & 0x3f));
    } else if (cp < 0x10000) {
        (*out)[(*n)++] = (char)(0xe0 | (cp >> 12));
        (*out)[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        (*out)[(*n)++] = (char)(0x80 | (cp & 0x3f));
    } else {
        (*out)[(*n)++] = (char)(0xf0 | (cp >> 18));
        (*out)[(*n)++] = (char)(0x80 | ((cp >> 12) & 0x3f));
        (*out)[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        (*out)[(*n)++] = (char)(0x80 | (cp & 0x3f));
    }
}

static char *jstring(JP *p) {
    char *out = NULL;
    size_t cap = 0, n = 0;

    if (p->i >= p->n || p->s[p->i] != '"')
        return NULL;
    p->i++;
    while (p->i < p->n) {
        unsigned char c = (unsigned char)p->s[p->i++];

        if (c == '"') {
            if (n + 1 >= cap) {
                cap = cap ? cap * 2 : 16;
                out = xrealloc(out, cap);
            }
            out[n] = '\0';
            return out;
        }
        if (c != '\\') {
            if (n + 2 >= cap) {
                cap = cap ? cap * 2 : 32;
                out = xrealloc(out, cap);
            }
            out[n++] = (char)c;
            continue;
        }
        if (p->i >= p->n)
            break;
        c = (unsigned char)p->s[p->i++];
        if (n + 8 >= cap) {
            cap = cap ? cap * 2 : 32;
            out = xrealloc(out, cap);
        }
        switch (c) {
        case '"': out[n++] = '"'; break;
        case '\\': out[n++] = '\\'; break;
        case '/': out[n++] = '/'; break;
        case 'b': out[n++] = '\b'; break;
        case 'f': out[n++] = '\f'; break;
        case 'n': out[n++] = '\n'; break;
        case 'r': out[n++] = '\r'; break;
        case 't': out[n++] = '\t'; break;
        case 'u': {
            unsigned cp = 0;
            int k;

            for (k = 0; k < 4 && p->i < p->n; k++) {
                int h = p->s[p->i++];

                cp <<= 4;
                if (h >= '0' && h <= '9') cp |= (unsigned)(h - '0');
                else if (h >= 'a' && h <= 'f') cp |= (unsigned)(h - 'a' + 10);
                else if (h >= 'A' && h <= 'F') cp |= (unsigned)(h - 'A' + 10);
            }
            if (cp >= 0xd800 && cp <= 0xdbff && p->i + 6 <= p->n &&
                p->s[p->i] == '\\' && p->s[p->i + 1] == 'u') {
                unsigned lo = 0;

                p->i += 2;
                for (k = 0; k < 4 && p->i < p->n; k++) {
                    int h = p->s[p->i++];

                    lo <<= 4;
                    if (h >= '0' && h <= '9') lo |= (unsigned)(h - '0');
                    else if (h >= 'a' && h <= 'f') lo |= (unsigned)(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') lo |= (unsigned)(h - 'A' + 10);
                }
                if (lo >= 0xdc00 && lo <= 0xdfff)
                    cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
            }
            {
                char *tmp = out;
                size_t tn = n, tc = cap;

                put_utf8(&tmp, &tc, &tn, cp);
                out = tmp;
                n = tn;
                cap = tc;
            }
            break;
        }
        default: out[n++] = (char)c; break;
        }
    }
    free(out);
    return NULL;
}

static JVal *jvalue(JP *p, int depth);

static JVal *jarray(JP *p, int depth) {
    JVal *v = xcalloc(1, sizeof *v);

    v->k = JV_ARR;
    p->i++;
    jskip(p);
    if (p->i < p->n && p->s[p->i] == ']') {
        p->i++;
        return v;
    }
    while (p->i < p->n) {
        JVal *e;

        jskip(p);
        e = jvalue(p, depth + 1);
        if (!e) {
            jv_free(v);
            return NULL;
        }
        v->arr = xrealloc(v->arr, (v->n + 1) * sizeof *v->arr);
        v->arr[v->n++] = e;
        jskip(p);
        if (p->i < p->n && p->s[p->i] == ',') {
            p->i++;
            continue;
        }
        if (p->i < p->n && p->s[p->i] == ']') {
            p->i++;
            return v;
        }
        break;
    }
    jv_free(v);
    return NULL;
}

static JVal *jobject(JP *p, int depth) {
    JVal *v = xcalloc(1, sizeof *v);

    v->k = JV_OBJ;
    p->i++;
    jskip(p);
    if (p->i < p->n && p->s[p->i] == '}') {
        p->i++;
        return v;
    }
    while (p->i < p->n) {
        char *key;
        JVal *e;

        jskip(p);
        key = jstring(p);
        if (!key) {
            jv_free(v);
            return NULL;
        }
        jskip(p);
        if (p->i >= p->n || p->s[p->i] != ':') {
            free(key);
            jv_free(v);
            return NULL;
        }
        p->i++;
        e = jvalue(p, depth + 1);
        if (!e) {
            free(key);
            jv_free(v);
            return NULL;
        }
        v->keys = xrealloc(v->keys, (v->n + 1) * sizeof *v->keys);
        v->vals = xrealloc(v->vals, (v->n + 1) * sizeof *v->vals);
        v->keys[v->n] = key;
        v->vals[v->n] = e;
        v->n++;
        jskip(p);
        if (p->i < p->n && p->s[p->i] == ',') {
            p->i++;
            continue;
        }
        if (p->i < p->n && p->s[p->i] == '}') {
            p->i++;
            return v;
        }
        break;
    }
    jv_free(v);
    return NULL;
}

static JVal *jvalue(JP *p, int depth) {
    JVal *v;
    size_t s;

    if (depth > 128)
        return NULL;
    jskip(p);
    if (p->i >= p->n)
        return NULL;
    switch (p->s[p->i]) {
    case 'n':
        if (p->i + 4 <= p->n && memcmp(p->s + p->i, "null", 4) == 0) {
            p->i += 4;
            v = xcalloc(1, sizeof *v);
            v->k = JV_NULL;
            return v;
        }
        return NULL;
    case 't':
        if (p->i + 4 <= p->n && memcmp(p->s + p->i, "true", 4) == 0) {
            p->i += 4;
            v = xcalloc(1, sizeof *v);
            v->k = JV_BOOL;
            v->b = true;
            return v;
        }
        return NULL;
    case 'f':
        if (p->i + 5 <= p->n && memcmp(p->s + p->i, "false", 5) == 0) {
            p->i += 5;
            v = xcalloc(1, sizeof *v);
            v->k = JV_BOOL;
            return v;
        }
        return NULL;
    case '"':
        v = xcalloc(1, sizeof *v);
        v->k = JV_STR;
        v->s = jstring(p);
        if (!v->s) {
            free(v);
            return NULL;
        }
        return v;
    case '[':
        return jarray(p, depth);
    case '{':
        return jobject(p, depth);
    default:
        break;
    }
    if (p->s[p->i] == '-' || isdigit((unsigned char)p->s[p->i])) {
        char *end = NULL;
        size_t st = p->i;

        while (p->i < p->n && (isdigit((unsigned char)p->s[p->i]) ||
                               p->s[p->i] == '-' || p->s[p->i] == '+' ||
                               p->s[p->i] == '.' || p->s[p->i] == 'e' ||
                               p->s[p->i] == 'E'))
            p->i++;
        v = xcalloc(1, sizeof *v);
        v->k = JV_NUM;
        {
            char *tmp = xmalloc(p->i - st + 1);

            memcpy(tmp, p->s + st, p->i - st);
            tmp[p->i - st] = '\0';
            v->num = strtod(tmp, &end);
            v->inum = (long long)v->num;
            free(tmp);
        }
        s = 0;
        (void)s;
        return v;
    }
    return NULL;
}

JVal *jv_parse(const char *text, size_t len) {
    JP p;
    JVal *v;

    p.s = text;
    p.n = len;
    p.i = 0;
    v = jvalue(&p, 0);
    if (!v)
        return NULL;
    jskip(&p);
    if (p.i != p.n) {
        jv_free(v);
        return NULL;
    }
    return v;
}

void jv_free(JVal *v) {
    size_t i;

    if (!v)
        return;
    if (v->k == JV_STR)
        free(v->s);
    else if (v->k == JV_ARR) {
        for (i = 0; i < v->n; i++)
            jv_free(v->arr[i]);
        free(v->arr);
    } else if (v->k == JV_OBJ) {
        for (i = 0; i < v->n; i++) {
            free(v->keys[i]);
            jv_free(v->vals[i]);
        }
        free(v->keys);
        free(v->vals);
    }
    free(v);
}

const JVal *jv_get(const JVal *o, const char *key) {
    size_t i;

    if (!o || o->k != JV_OBJ || !key)
        return NULL;
    for (i = 0; i < o->n; i++)
        if (strcmp(o->keys[i], key) == 0)
            return o->vals[i];
    return NULL;
}

const char *jv_str(const JVal *v, const char *def) {
    return v && v->k == JV_STR && v->s ? v->s : def;
}

long long jv_int(const JVal *v, long long def) {
    return v && v->k == JV_NUM ? v->inum : def;
}
