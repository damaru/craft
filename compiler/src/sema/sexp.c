#include "sexp.h"

#include "codes.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define SEXP_MAX_DEPTH 256

typedef struct {
    SexpDoc *doc;
    Diags *d;
    FileId file;
    const char *s;
    size_t n, i;
    bool err;
} P;

static Pos at(const P *p, size_t off) {
    return (Pos){p->file, (uint32_t)off};
}

static void fail(P *p, size_t off, const char *fmt, ...) {
    char buf[256];
    va_list ap;

    if (p->err)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(p->d, SEV_ERROR, E_114, at(p, off), "%s", buf);
    p->err = true;
}

static SexpNode *node_new(P *p, SexpKind kind, size_t off) {
    SexpNode *x = arena_alloc(p->doc->arena, sizeof *x);

    x->kind = kind;
    x->off = (uint32_t)off;
    x->end = (uint32_t)p->i;
    return x;
}

static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool is_delim(char c) {
    return is_space(c) || c == '(' || c == ')' || c == ';' || c == '"';
}

static void skip(P *p) {
    while (p->i < p->n) {
        char c = p->s[p->i];

        if (is_space(c)) {
            p->i++;
            continue;
        }
        if (c == ';') {
            while (p->i < p->n && p->s[p->i] != '\n')
                p->i++;
            continue;
        }
        break;
    }
}

static int hexval(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static SexpNode *parse_node(P *p, int depth);

static SexpNode *parse_list(P *p, int depth) {
    size_t start = p->i;
    SexpNode *head = NULL, *tail = NULL;

    p->i++;
    if (depth >= SEXP_MAX_DEPTH) {
        fail(p, start, "s-expression nested too deeply");
        return NULL;
    }
    for (;;) {
        SexpNode *kid;

        skip(p);
        if (p->i >= p->n) {
            fail(p, start, "unterminated list");
            return NULL;
        }
        if (p->s[p->i] == ')') {
            p->i++;
            break;
        }
        kid = parse_node(p, depth + 1);
        if (!kid)
            return NULL;
        if (tail)
            tail->next = kid;
        else
            head = kid;
        tail = kid;
    }

    SexpNode *x = node_new(p, SEXP_LIST, start);

    x->kids = head;
    return x;
}

static SexpNode *parse_atom(P *p) {
    size_t start = p->i;
    SexpNode *x;

    while (p->i < p->n && !is_delim(p->s[p->i]))
        p->i++;
    x = node_new(p, SEXP_ATOM, start);
    x->len = (uint32_t)(p->i - start);
    x->text = arena_strndup(p->doc->arena, p->s + start, x->len);
    return x;
}

static SexpNode *parse_string(P *p) {
    size_t start = p->i;
    Sb b;
    SexpNode *x;

    p->i++;
    sb_init(&b);
    while (p->i < p->n) {
        char c = p->s[p->i++];

        if (c == '"') {
            x = node_new(p, SEXP_STRING, start);
            x->len = (uint32_t)sb_len(&b);
            x->text = arena_strndup(p->doc->arena, sb_str(&b), sb_len(&b));
            sb_free(&b);
            return x;
        }
        if (c == '\n') {
            fail(p, start, "unterminated string");
            goto bad;
        }
        if (c != '\\') {
            sb_putc(&b, c);
            continue;
        }
        if (p->i >= p->n) {
            fail(p, start, "unterminated string");
            goto bad;
        }
        c = p->s[p->i++];
        switch (c) {
        case '\\': sb_putc(&b, '\\'); break;
        case '"':  sb_putc(&b, '"');  break;
        case 'n':  sb_putc(&b, '\n'); break;
        case 'r':  sb_putc(&b, '\r'); break;
        case 't':  sb_putc(&b, '\t'); break;
        case '0':  sb_putc(&b, '\0'); break;
        case 'x': {
            int hi, lo;

            if (p->i + 2 > p->n || (hi = hexval(p->s[p->i])) < 0 ||
                (lo = hexval(p->s[p->i + 1])) < 0) {
                fail(p, p->i - 2, "invalid \\x escape in string");
                goto bad;
            }
            p->i += 2;
            sb_putc(&b, (char)((hi << 4) | lo));
            break;
        }
        default:
            fail(p, p->i - 2, "invalid escape '\\%c' in string", c);
            goto bad;
        }
    }
    fail(p, start, "unterminated string");

bad:
    sb_free(&b);
    return NULL;
}

static SexpNode *parse_node(P *p, int depth) {
    skip(p);
    if (p->i >= p->n) {
        fail(p, p->i, "unexpected end of input");
        return NULL;
    }
    switch (p->s[p->i]) {
    case '(': return parse_list(p, depth);
    case ')': fail(p, p->i, "unexpected ')'"); return NULL;
    case '"': return parse_string(p);
    default:  return parse_atom(p);
    }
}

static bool is_section(const SexpNode *n) {
    return n && n->kind == SEXP_LIST && n->kids &&
           n->kids->kind == SEXP_ATOM && n->kids->len > 1 &&
           n->kids->text[0] == '@';
}

static void add_section(SexpDoc *doc, SexpNode *form) {
    SexpSection *s;

    if (doc->nsec == doc->capsec) {
        doc->capsec = doc->capsec ? doc->capsec * 2 : 8;
        doc->secs = xrealloc(doc->secs, doc->capsec * sizeof *doc->secs);
    }
    s = &doc->secs[doc->nsec++];
    s->name = arena_strndup(doc->arena, form->kids->text + 1,
                            form->kids->len - 1);
    s->form = form;
    s->raw = doc->text + form->off;
    s->rawlen = form->end - form->off;
}

SexpDoc *sexp_doc_new(void) {
    SexpDoc *doc = xcalloc(1, sizeof *doc);

    doc->arena = arena_new();
    doc->own_arena = true;
    return doc;
}

SexpDoc *sexp_doc_new_in(Arena *a) {
    SexpDoc *doc = xcalloc(1, sizeof *doc);

    doc->arena = a;
    doc->own_arena = false;
    return doc;
}

void sexp_doc_free(SexpDoc *doc) {
    if (!doc)
        return;
    if (doc->own_arena)
        arena_free(doc->arena);
    free(doc->secs);
    free(doc);
}

SexpNode *sexp_read(SexpDoc *doc, Diags *d, FileId file, const char *text,
                    size_t len) {
    P p = {doc, d, file, text, len, 0, false};
    SexpNode *head = NULL, *tail = NULL, *form;

    if (len > UINT32_MAX) {
        diag_add(d, SEV_ERROR, E_114, (Pos){file, 0},
                 "interface text is too large");
        return NULL;
    }
    doc->text = text;
    doc->len = len;
    doc->root = node_new(&p, SEXP_LIST, 0);
    doc->root->end = (uint32_t)len;
    doc->root->len = (uint32_t)len;

    while (!p.err) {
        skip(&p);
        if (p.i >= p.n)
            break;
        form = parse_node(&p, 0);
        if (!form)
            break;
        if (tail)
            tail->next = form;
        else
            head = form;
        tail = form;
    }
    if (p.err)
        return NULL;

    doc->root->kids = head;
    for (form = head; form; form = form->next)
        if (is_section(form))
            add_section(doc, form);
    return doc->root;
}

SexpNode *sexp_make_atom(Arena *a, const char *s) {
    size_t n = strlen(s);
    SexpNode *x = arena_alloc(a, sizeof *x);

    x->kind = SEXP_ATOM;
    x->text = arena_strndup(a, s, n);
    x->len = (uint32_t)n;
    return x;
}

SexpNode *sexp_make_string(Arena *a, const char *bytes, size_t len) {
    SexpNode *x = arena_alloc(a, sizeof *x);

    x->kind = SEXP_STRING;
    x->text = arena_strndup(a, bytes, len);
    x->len = (uint32_t)len;
    return x;
}

SexpNode *sexp_make_list(Arena *a, SexpNode *const *kids, size_t n) {
    SexpNode *x = arena_alloc(a, sizeof *x);
    SexpNode *head = NULL, *tail = NULL;

    for (size_t i = 0; i < n; i++) {
        if (!kids[i])
            continue;
        kids[i]->next = NULL;
        if (tail)
            tail->next = kids[i];
        else
            head = kids[i];
        tail = kids[i];
    }
    x->kind = SEXP_LIST;
    x->kids = head;
    return x;
}

SexpKind sexp_kind(const SexpNode *n) {
    return n ? n->kind : SEXP_NONE;
}

SexpNode *sexp_next(const SexpNode *n) {
    return n ? n->next : NULL;
}

SexpNode *sexp_head(const SexpNode *list) {
    return list && list->kind == SEXP_LIST ? list->kids : NULL;
}

size_t sexp_child_count(const SexpNode *list) {
    size_t n = 0;

    if (!list || list->kind != SEXP_LIST)
        return 0;
    for (const SexpNode *k = list->kids; k; k = k->next)
        n++;
    return n;
}

SexpNode *sexp_child(const SexpNode *list, size_t i) {
    const SexpNode *k;

    if (!list || list->kind != SEXP_LIST)
        return NULL;
    for (k = list->kids; k; k = k->next)
        if (i-- == 0)
            return (SexpNode *)k;
    return NULL;
}

const char *sexp_atom_text(const SexpNode *n, size_t *len_out) {
    if (!n || n->kind != SEXP_ATOM)
        return NULL;
    if (len_out)
        *len_out = n->len;
    return n->text;
}

const char *sexp_str_data(const SexpNode *n, size_t *len_out) {
    if (!n || n->kind != SEXP_STRING)
        return NULL;
    if (len_out)
        *len_out = n->len;
    return n->text;
}

bool sexp_is_atom(const SexpNode *n, const char *s) {
    size_t len = strlen(s);

    return n && n->kind == SEXP_ATOM && n->len == len &&
           memcmp(n->text, s, len) == 0;
}

bool sexp_u64(const SexpNode *n, uint64_t *out) {
    char *end;
    unsigned long long v;

    if (!n || n->kind != SEXP_ATOM)
        return false;
    if (n->text[0] == '-' || n->text[0] == '+')
        return false;
    if (n->len > 2 && n->text[0] == '0' && (n->text[1] == 'x' || n->text[1] == 'X'))
        v = strtoull(n->text, &end, 16);
    else
        v = strtoull(n->text, &end, 10);
    if (end != n->text + n->len)
        return false;
    *out = (uint64_t)v;
    return true;
}

size_t sexp_section_count(const SexpDoc *doc) {
    return doc ? doc->nsec : 0;
}

const SexpSection *sexp_section_at(const SexpDoc *doc, size_t i) {
    return doc && i < doc->nsec ? &doc->secs[i] : NULL;
}

const SexpSection *sexp_section_find(const SexpDoc *doc, const char *name) {
    size_t i;

    for (i = 0; doc && i < doc->nsec; i++)
        if (strcmp(doc->secs[i].name, name) == 0)
            return &doc->secs[i];
    return NULL;
}

static void put_escaped(Sb *out, const char *s, size_t n) {
    size_t i;

    sb_putc(out, '"');
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];

        switch (c) {
        case '\\': sb_puts(out, "\\\\"); break;
        case '"':  sb_puts(out, "\\\""); break;
        case '\n': sb_puts(out, "\\n"); break;
        case '\r': sb_puts(out, "\\r"); break;
        case '\t': sb_puts(out, "\\t"); break;
        case '\0': sb_puts(out, "\\0"); break;
        default:
            if (c < 0x20 || c == 0x7f)
                sb_printf(out, "\\x%02x", c);
            else
                sb_putc(out, (char)c);
            break;
        }
    }
    sb_putc(out, '"');
}

void sexp_write_canonical(Sb *out, const SexpNode *n) {
    bool first;

    if (!n) {
        sb_puts(out, "()");
        return;
    }
    switch (n->kind) {
    case SEXP_ATOM:
        sb_putn(out, n->text, n->len);
        break;
    case SEXP_STRING:
        put_escaped(out, n->text, n->len);
        break;
    case SEXP_LIST:
        sb_putc(out, '(');
        first = true;
        for (const SexpNode *k = n->kids; k; k = k->next) {
            if (!first)
                sb_putc(out, ' ');
            sexp_write_canonical(out, k);
            first = false;
        }
        sb_putc(out, ')');
        break;
    case SEXP_NONE:
        sb_puts(out, "()");
        break;
    }
}

void sexp_write(Sb *out, const SexpNode *n) {
    if (is_section(n) && n->kids->next) {
        sb_putc(out, '(');
        sb_putn(out, n->kids->text, n->kids->len);
        for (const SexpNode *k = n->kids->next; k; k = k->next) {
            sb_puts(out, "\n  ");
            sexp_write_canonical(out, k);
        }
        sb_putc(out, '\n');
        sb_putc(out, ')');
        return;
    }
    sexp_write_canonical(out, n);
}

void sexp_write_section(Sb *out, const SexpSection *s) {
    if (!s)
        return;
    if (s->rawlen) {
        sb_putn(out, s->raw, s->rawlen);
    } else {
        sexp_write(out, s->form);
    }
    sb_putc(out, '\n');
}
