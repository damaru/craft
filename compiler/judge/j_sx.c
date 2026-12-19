#include "j.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static char *j_strdup(const char *s, size_t len) {
    char *p = (char *)malloc(len + 1);
    if (!p)
        exit(2);
    if (len)
        memcpy(p, s, len);
    p[len] = '\0';
    return p;
}

JSx *j_sx_atom(const char *s) {
    JSx *n = (JSx *)calloc(1, sizeof *n);
    if (!n) exit(2);
    n->kind = JSX_ATOM;
    n->text = j_strdup(s ? s : "", s ? strlen(s) : 0);
    return n;
}

JSx *j_sx_list(JSx **kids, size_t n) {
    JSx *l = (JSx *)calloc(1, sizeof *l);
    if (!l) exit(2);
    l->kind = JSX_LIST;
    l->n = n;
    l->cap = n;
    if (n) {
        l->kids = (JSx **)malloc(n * sizeof *l->kids);
        if (!l->kids) exit(2);
        memcpy(l->kids, kids, n * sizeof *l->kids);
    }
    return l;
}

JSx *j_sx_clone(const JSx *n) {
    size_t i;
    JSx *c;

    if (!n)
        return NULL;
    c = (JSx *)calloc(1, sizeof *c);
    if (!c) exit(2);
    c->kind = n->kind;
    if (n->kind != JSX_LIST) {
        c->text = j_strdup(n->text ? n->text : "", n->text ? strlen(n->text) : 0);
        return c;
    }
    c->n = c->cap = n->n;
    if (n->n) {
        c->kids = (JSx **)malloc(n->n * sizeof *c->kids);
        if (!c->kids) exit(2);
        for (i = 0; i < n->n; i++)
            c->kids[i] = j_sx_clone(n->kids[i]);
    }
    return c;
}

void j_sx_free(JSx *n) {
    size_t i;

    if (!n)
        return;
    if (n->kind == JSX_LIST) {
        for (i = 0; i < n->n; i++)
            j_sx_free(n->kids[i]);
        free(n->kids);
    } else {
        free(n->text);
    }
    free(n);
}

bool j_atom_is(const JSx *n, const char *s) {
    return n && n->kind == JSX_ATOM && n->text && strcmp(n->text, s) == 0;
}

bool j_is_tag(const JSx *n, const char *tag) {
    return n && n->kind == JSX_LIST && n->n > 0 && j_atom_is(n->kids[0], tag);
}

bool j_parse_u64(const char *s, uint64_t *out) {
    char *end = NULL;
    unsigned long long v;

    if (!s || !*s)
        return false;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        v = strtoull(s + 2, &end, 16);
    else
        v = strtoull(s, &end, 10);
    if (!end || *end != '\0')
        return false;
    *out = (uint64_t)v;
    return true;
}

bool j_sx_eq(const JSx *a, const JSx *b) {
    size_t i;

    if (a == b) return true;
    if (!a || !b || a->kind != b->kind) return false;
    if (a->kind != JSX_LIST)
        return strcmp(a->text ? a->text : "", b->text ? b->text : "") == 0;
    if (a->n != b->n) return false;
    for (i = 0; i < a->n; i++)
        if (!j_sx_eq(a->kids[i], b->kids[i]))
            return false;
    return true;
}

typedef struct JReader {
    const char *src;
    size_t len;
    size_t pos;
} JReader;

static void skip_ws(JReader *r) {
    while (r->pos < r->len) {
        char ch = r->src[r->pos];
        if (ch == ';') {
            while (r->pos < r->len && r->src[r->pos] != '\n')
                r->pos++;
        } else if (isspace((unsigned char)ch)) {
            r->pos++;
        } else {
            break;
        }
    }
}

static JSx *parse_expr(JReader *r) {
    skip_ws(r);
    if (r->pos >= r->len)
        return NULL;
    if (r->src[r->pos] == '(') {
        JSx *lst = (JSx *)calloc(1, sizeof *lst);
        if (!lst) exit(2);
        lst->kind = JSX_LIST;
        r->pos++;
        for (;;) {
            JSx *el;
            skip_ws(r);
            if (r->pos >= r->len) {
                j_sx_free(lst);
                return NULL;
            }
            if (r->src[r->pos] == ')') {
                r->pos++;
                return lst;
            }
            el = parse_expr(r);
            if (!el) {
                j_sx_free(lst);
                return NULL;
            }
            if (lst->n == lst->cap) {
                size_t ncap = lst->cap ? lst->cap * 2 : 8;
                JSx **nk = (JSx **)realloc(lst->kids, ncap * sizeof *nk);
                if (!nk) exit(2);
                lst->kids = nk;
                lst->cap = ncap;
            }
            lst->kids[lst->n++] = el;
        }
    }
    if (r->src[r->pos] == '"') {
        size_t cap = 32, len = 0;
        char *buf = (char *)malloc(cap);
        JSx *n;
        if (!buf) exit(2);
        r->pos++;
        while (r->pos < r->len && r->src[r->pos] != '"') {
            char ch = r->src[r->pos++];
            if (ch == '\\' && r->pos < r->len) {
                char e = r->src[r->pos++];
                if (e == 'n') ch = '\n';
                else if (e == 'r') ch = '\r';
                else if (e == 't') ch = '\t';
                else ch = e;
            }
            if (len + 2 > cap) {
                cap *= 2;
                buf = (char *)realloc(buf, cap);
                if (!buf) exit(2);
            }
            buf[len++] = ch;
        }
        if (r->pos >= r->len || r->src[r->pos] != '"') {
            free(buf);
            return NULL;
        }
        r->pos++;
        buf[len] = '\0';
        n = (JSx *)calloc(1, sizeof *n);
        if (!n) exit(2);
        n->kind = JSX_STR;
        n->text = buf;
        return n;
    }
    {
        size_t start = r->pos;
        while (r->pos < r->len) {
            char ch = r->src[r->pos];
            if (isspace((unsigned char)ch) || ch == '(' || ch == ')' || ch == ';' || ch == '"')
                break;
            r->pos++;
        }
        if (r->pos == start)
            return NULL;
        {
            JSx *n = (JSx *)calloc(1, sizeof *n);
            if (!n) exit(2);
            n->kind = JSX_ATOM;
            n->text = j_strdup(r->src + start, r->pos - start);
            return n;
        }
    }
}

JSx *j_parse_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    long sz;
    char *buf;
    size_t got;
    JReader r;
    JSx *root;

    if (!fp)
        return NULL;
    if (fseek(fp, 0, SEEK_END) != 0 || (sz = ftell(fp)) < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[got] = '\0';

    r.src = buf;
    r.len = got;
    r.pos = 0;
    root = parse_expr(&r);
    free(buf);
    return root;
}
