#define _POSIX_C_SOURCE 200809L
#include "cmd_sema.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "base/strbuf.h"
#include "tools/fmt.h"
#include "tools/jsonval.h"
#include "tools/text.h"

/* ---- tiny source tokenizer ------------------------------------------------ */

typedef enum { LT_IDENT, LT_KEYWORD, LT_STRING, LT_NUMBER, LT_PUNCT, LT_DOC, LT_COMMENT } LKind;
typedef struct {
    const char *p;
    size_t n;
    size_t lo, hi;
    int line, col;
    LKind k;
} LTok;

typedef struct {
    LTok *v;
    size_t n, cap;
} LToks;

static void lt_push(LToks *t, LTok x) {
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 128;
        t->v = xrealloc(t->v, t->cap * sizeof *t->v);
    }
    t->v[t->n++] = x;
}

static bool is_id0(char c) { return isalpha((unsigned char)c) || c == '_'; }
static bool is_idc(char c) { return isalnum((unsigned char)c) || c == '_'; }

static bool ltok_word(const LTok *t, const char *s) {
    size_t n = strlen(s);

    return t && t->k != LT_STRING && t->k != LT_DOC && t->k != LT_COMMENT &&
           t->n == n && memcmp(t->p, s, n) == 0;
}

static LToks lex_lsp(const char *s, size_t len) {
    LToks out = { 0 };
    size_t i = 0;
    int line = 0, col = 0;

    if (len >= 3 && memcmp(s, "\xEF\xBB\xBF", 3) == 0)
        i = 3;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        size_t st = i;
        int sl = line, sc = col;
        LTok t;

        if (c == '\n') { i++; line++; col = 0; continue; }
        if (c == '\r') { i++; continue; }
        if (c == ' ' || c == '\t') { i++; col++; continue; }
        if (c == '/' && i + 1 < len && s[i + 1] == '/') {
            bool doc = i + 2 < len && s[i + 2] == '/' &&
                       !(i + 3 < len && s[i + 3] == '/');
            i += 2;
            while (i < len && s[i] != '\n') { i++; col++; }
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc;
            t.k = doc ? LT_DOC : LT_COMMENT;
            lt_push(&out, t);
            continue;
        }
        if (c == '/' && i + 1 < len && s[i + 1] == '*') {
            i += 2;
            while (i + 1 < len && !(s[i] == '*' && s[i + 1] == '/')) {
                if (s[i] == '\n') { line++; col = 0; } else col++;
                i++;
            }
            if (i + 1 < len) i += 2;
            else i = len;
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc; t.k = LT_COMMENT;
            lt_push(&out, t);
            continue;
        }
        if (c == 'r' && i + 1 < len && (s[i + 1] == '"' || s[i + 1] == '#')) {
            size_t j = i + 1;
            int hashes = 0;

            while (j < len && s[j] == '#') { hashes++; j++; }
            if (j < len && s[j] == '"') {
                j++;
                for (;;) {
                    if (j >= len) break;
                    if (s[j] == '"') {
                        int k = 0;
                        while (k < hashes && j + 1 < len && s[j + 1 + (size_t)k] == '#')
                            k++;
                        if (k == hashes) { j += 1 + (size_t)hashes; break; }
                    }
                    if (s[j] == '\n') { line++; col = 0; } else col++;
                    j++;
                }
                i = j;
                memset(&t, 0, sizeof t);
                t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
                t.line = sl; t.col = sc; t.k = LT_STRING;
                lt_push(&out, t);
                continue;
            }
        }
        if (c == '"' || c == '\'') {
            char q = (char)c;

            i++;
            while (i < len && s[i] != q) {
                if (s[i] == '\\' && i + 1 < len) i++;
                if (s[i] == '\n') { line++; col = 0; } else col++;
                i++;
            }
            if (i < len) i++;
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc; t.k = LT_STRING;
            lt_push(&out, t);
            continue;
        }
        if (is_id0((char)c)) {
            i++;
            while (i < len && is_idc(s[i])) i++;
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc; t.k = LT_IDENT;
            lt_push(&out, t);
            col += (int)(i - st);
            continue;
        }
        if (isdigit(c)) {
            i++;
            while (i < len && (isalnum((unsigned char)s[i]) || s[i] == '_' ||
                               s[i] == '.' || s[i] == '#'))
                i++;
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = i - st; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc; t.k = LT_NUMBER;
            lt_push(&out, t);
            col += (int)(i - st);
            continue;
        }
        {
            static const char *two[] = {
                "->", "=>", "..", "==", "!=", "<=", ">=", "&&", "||",
                "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>",
                NULL
            };
            size_t tl = 1;

            for (size_t z = 0; two[z]; z++)
                if (i + 2 <= len && s[i] == two[z][0] && s[i + 1] == two[z][1]) {
                    tl = 2;
                    break;
                }
            i += tl;
            memset(&t, 0, sizeof t);
            t.p = s + st; t.n = tl; t.lo = st; t.hi = i;
            t.line = sl; t.col = sc; t.k = LT_PUNCT;
            lt_push(&out, t);
            col += (int)tl;
            continue;
        }
    }
    return out;
}

/* ---- per-document symbol index ------------------------------------------- */

typedef struct {
    char *name;
    char *kind;
    char *sig;
    char *doc;
    int line, col;
    size_t lo, hi;
    int symkind;
} LSym;

typedef struct {
    LSym *v;
    size_t n, cap;
} LSyms;

typedef struct {
    char *alias;
    char *path;
} LImport;

typedef struct Doc {
    char *uri;
    char *path;
    char *text;
    size_t len;
    long long version;
    LSyms syms;
    LImport *imports;
    size_t nimports;
} Doc;

typedef struct {
    const char *argv0;
    Doc *docs;
    size_t ndocs, capdocs;
    unsigned tmpseq;
} Lsp;

static void sym_push(LSyms *s, LSym x) {
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 64;
        s->v = xrealloc(s->v, s->cap * sizeof *s->v);
    }
    s->v[s->n++] = x;
}

static char *sdup(const char *s, size_t n) {
    char *p = xmalloc(n + 1);

    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

static char *sdup0(const char *s) { return sdup(s ? s : "", s ? strlen(s) : 0); }

static int lsp_symkind(const char *k) {
    if (strcmp(k, "function") == 0) return 12;
    if (strcmp(k, "method") == 0) return 6;
    if (strcmp(k, "struct") == 0) return 23;
    if (strcmp(k, "enum") == 0) return 10;
    if (strcmp(k, "union") == 0) return 23;
    if (strcmp(k, "type") == 0) return 26;
    if (strcmp(k, "const") == 0) return 14;
    if (strcmp(k, "var") == 0) return 13;
    if (strcmp(k, "field") == 0) return 8;
    if (strcmp(k, "variant") == 0) return 22;
    if (strcmp(k, "requirement") == 0) return 11;
    return 13;
}

static char *compact_sig(const char *s, size_t len, size_t lo, size_t hi) {
    Sb b;
    bool sp = false;
    size_t i, end = hi < len ? hi : len;
    int depth = 0;
    bool str = false, chr = false;

    sb_init(&b);
    for (i = lo; i < end; i++) {
        char c = s[i], n = i + 1 < end ? s[i + 1] : '\0';

        if (str || chr) {
            if (!sp && b.n) sp = true;
            if (sp) { sb_putc(&b, ' '); sp = false; }
            sb_putc(&b, c);
            if (c == '\\' && i + 1 < end) { sb_putc(&b, n); i++; }
            else if ((str && c == '"') || (chr && c == '\'')) str = chr = false;
            continue;
        }
        if (c == '"') { str = true; if (sp && b.n) { sb_putc(&b, ' '); sp = false; } sb_putc(&b, c); continue; }
        if (c == '\'') { chr = true; if (sp && b.n) { sb_putc(&b, ' '); sp = false; } sb_putc(&b, c); continue; }
        if (c == '/' && n == '/') {
            while (i < end && s[i] != '\n') i++;
            sp = true;
            continue;
        }
        if (c == '(' || c == '[') depth++;
        else if ((c == ')' || c == ']') && depth > 0) depth--;
        if (depth == 0 && (c == '{' || c == ';'))
            break;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            sp = true;
            continue;
        }
        if (sp && b.n && c != ',' && c != ')' && c != ']' && c != ':' &&
            b.p[b.n - 1] != '(' && b.p[b.n - 1] != '[' && b.p[b.n - 1] != '.')
            sb_putc(&b, ' ');
        sp = false;
        sb_putc(&b, c);
        if (b.n > 240)
            break;
    }
    {
        char *r = sdup(sb_str(&b), sb_len(&b));

        sb_free(&b);
        return r;
    }
}

static char *line_sig(const char *s, size_t len, size_t lo) {
    size_t e = lo;

    while (e < len && s[e] != '\n' && s[e] != '\r')
        e++;
    while (e > lo && (s[e - 1] == ' ' || s[e - 1] == '\t'))
        e--;
    return compact_sig(s, len, lo, e);
}

static void index_add_sym(Doc *d, const char *name, size_t namelen, const char *kind,
                          size_t lo, size_t hi, int line, int col, const char *sig,
                          const char *doc) {
    LSym x;

    memset(&x, 0, sizeof x);
    x.name = sdup(name, namelen);
    x.kind = sdup0(kind);
    x.sig = sdup0(sig);
    x.doc = sdup0(doc);
    x.line = line;
    x.col = col;
    x.lo = lo;
    x.hi = hi;
    x.symkind = lsp_symkind(kind);
    sym_push(&d->syms, x);
}

static char *strip_doc_line(const LTok *t) {
    size_t p = 3, n = t->n;
    const char *s = t->p;

    while (p < n && (s[p] == ' ' || s[p] == '\t')) p++;
    while (n > p && (s[n - 1] == '\r' || s[n - 1] == '\n' ||
                     s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
    return sdup(s + p, n - p);
}

static void index_doc(Doc *d) {
    LToks ts = lex_lsp(d->text, d->len);
    Sb pend = { 0 };
    bool have_pend = false;

    for (size_t i = 0; i <= d->syms.n; i++)
        ;
    d->syms.n = 0;
    for (size_t i = 0; i < ts.n; i++) {
        LTok *t = &ts.v[i];

        if (t->k == LT_DOC) {
            char *ln = strip_doc_line(t);

            if (have_pend) sb_putc(&pend, '\n');
            sb_puts(&pend, ln);
            have_pend = true;
            free(ln);
            continue;
        }
        if (t->k == LT_COMMENT) {
            continue;
        }
        if (t->k == LT_IDENT && ltok_word(t, "include") && i + 2 < ts.n &&
            ltok_word(&ts.v[i + 1], "(") && ts.v[i + 2].k == LT_STRING &&
            ts.v[i + 2].n >= 2 && ts.v[i + 2].p[0] == '"') {
            char *rel = sdup(ts.v[i + 2].p + 1, ts.v[i + 2].n - 2);
            char *alias = NULL;

            if (i >= 3 && ltok_word(&ts.v[i - 1], "=") &&
                ts.v[i - 2].k == LT_IDENT) {
                if (i >= 4 && ltok_word(&ts.v[i - 3], "use")) {
                    alias = sdup(ts.v[i - 2].p, ts.v[i - 2].n);
                }
            }
            if (alias || rel[0] != '/') {
                /* Resolve relative to the current document's directory. */
                const char *slash = strrchr(d->path, '/');
                char *full;

                if (rel[0] == '/' || (rel[0] == '.' && rel[1] == '.')) {
                    full = sdup0(rel);
                } else if (slash) {
                    size_t dl = (size_t)(slash - d->path + 1);

                    full = xmalloc(dl + strlen(rel) + 1);
                    memcpy(full, d->path, dl);
                    strcpy(full + dl, rel);
                } else {
                    full = sdup0(rel);
                }
                d->imports = xrealloc(d->imports, (d->nimports + 1) * sizeof *d->imports);
                d->imports[d->nimports].alias = alias;
                d->imports[d->nimports].path = full;
                d->nimports++;
            }
            free(rel);
        }
        if (t->k == LT_IDENT && (ltok_word(t, "pub") ||
                                 ltok_word(t, "unsafe") ||
                                 ltok_word(t, "comptime") ||
                                 ltok_word(t, "async"))) {
            /* modifiers between a doc comment and its item */
            continue;
        }
        if (t->k == LT_IDENT) {
            const char *kw = NULL;
            const char *kind = NULL;
            int name_i = -1;

            if (t->n == 2 && memcmp(t->p, "fn", 2) == 0) {
                kw = "fn";
                kind = "function";
                if (i + 1 < ts.n && ts.v[i + 1].k == LT_IDENT)
                    name_i = (int)i + 1;
                if (name_i > 0 && name_i + 1 < (int)ts.n &&
                    ltok_word(&ts.v[name_i + 1], "(")) {
                    int depth = 0;
                    int j = name_i + 1;

                    for (; j < (int)ts.n; j++) {
                        if (ltok_word(&ts.v[j], "(")) depth++;
                        else if (ltok_word(&ts.v[j], ")")) {
                            depth--;
                            if (depth == 0) { j++; break; }
                        }
                    }
                    if (j + 1 < (int)ts.n && ltok_word(&ts.v[j], ".") &&
                        ts.v[j + 1].k == LT_IDENT) {
                        name_i = j + 1;
                        kind = "method";
                    }
                }
                if (name_i < 0) { sb_free(&pend); free(ts.v); return; }
            } else if ((t->n == 6 && memcmp(t->p, "struct", 6) == 0) ||
                       (t->n == 4 && memcmp(t->p, "enum", 4) == 0) ||
                       (t->n == 5 && memcmp(t->p, "union", 5) == 0) ||
                       (t->n == 4 && memcmp(t->p, "type", 4) == 0) ||
                       (t->n == 11 && memcmp(t->p, "requirement", 11) == 0)) {
                kw = "type";
                if (t->n == 6) kind = "struct";
                else if (t->n == 4 && t->p[0] == 'e') kind = "enum";
                else if (t->n == 5) kind = "union";
                else if (t->n == 4) kind = "type";
                else kind = "requirement";
                if (i + 1 < ts.n && ts.v[i + 1].k == LT_IDENT)
                    name_i = (int)i + 1;
            } else if ((t->n == 5 && memcmp(t->p, "const", 5) == 0) ||
                       (t->n == 3 && memcmp(t->p, "var", 3) == 0)) {
                kind = t->p[0] == 'c' ? "const" : "var";
                if (i + 1 < ts.n && ts.v[i + 1].k == LT_IDENT)
                    name_i = (int)i + 1;
            }
            if (kw && name_i >= 0 && name_i < (int)ts.n) {
                LTok *nt = &ts.v[name_i];
                size_t hi = t->hi;
                char *sig;
                char *doc = have_pend ? sdup0(sb_str(&pend)) : sdup0("");

                if (strcmp(kind, "const") == 0 || strcmp(kind, "var") == 0)
                    sig = line_sig(d->text, d->len, t->lo);
                else
                    sig = compact_sig(d->text, d->len, t->lo, d->len > t->lo + 600 ? t->lo + 600 : d->len);
                if (strcmp(kind, "function") == 0 && nt->k == LT_IDENT) {
                    /* compact_sig already stops at the body brace */
                    (void)hi;
                }
                index_add_sym(d, nt->p, nt->n, kind, nt->lo, nt->hi,
                              nt->line, nt->col, sig, doc);
                free(sig);
                free(doc);
                sb_clear(&pend);
                have_pend = false;

                /* Fields of structs/unions and variants of enums. */
                if ((strcmp(kind, "struct") == 0 || strcmp(kind, "union") == 0 ||
                     strcmp(kind, "enum") == 0) && i + 2 < ts.n) {
                    size_t j = i + 2;
                    int depth = 0;

                    while (j < ts.n && !ltok_word(&ts.v[j], "{")) j++;
                    if (j < ts.n) {
                        depth = 1;
                        j++;
                        while (j < ts.n && depth > 0) {
                            LTok *u = &ts.v[j];

                            if (ltok_word(u, "{")) { depth++; j++; continue; }
                            if (ltok_word(u, "}")) { depth--; j++; continue; }
                            if (depth == 1 && u->k == LT_IDENT) {
                                if (j + 1 < ts.n && ltok_word(&ts.v[j + 1], ":")) {
                                    char *fs = line_sig(d->text, d->len, u->lo);

                                    index_add_sym(d, u->p, u->n, "field", u->lo, u->hi,
                                                  u->line, u->col, fs, "");
                                    free(fs);
                                } else if (strcmp(kind, "enum") == 0 &&
                                           (j == 0 || ltok_word(&ts.v[j - 1], ",") ||
                                            ltok_word(&ts.v[j - 1], "{") ||
                                            ltok_word(&ts.v[j - 1], "}"))) {
                                    char *vs = line_sig(d->text, d->len, u->lo);

                                    index_add_sym(d, u->p, u->n, "variant", u->lo, u->hi,
                                                  u->line, u->col, vs, "");
                                    free(vs);
                                }
                            }
                            j++;
                        }
                    }
                }
                continue;
            }
        }
        /* A non-doc comment or unrelated token ends a pending doc block when
           it is not a modifier or a declaration keyword. */
        if (have_pend && !(t->k == LT_DOC)) {
            sb_clear(&pend);
            have_pend = false;
        }
    }
    sb_free(&pend);
    free(ts.v);
}

/* ---- JSON output helpers ------------------------------------------------- */

static void sb_jstr(Sb *b, const char *s) {
    sb_putc(b, '"');
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;

        switch (c) {
        case '"': sb_puts(b, "\\\""); break;
        case '\\': sb_puts(b, "\\\\"); break;
        case '\b': sb_puts(b, "\\b"); break;
        case '\f': sb_puts(b, "\\f"); break;
        case '\n': sb_puts(b, "\\n"); break;
        case '\r': sb_puts(b, "\\r"); break;
        case '\t': sb_puts(b, "\\t"); break;
        default:
            if (c < 0x20) sb_printf(b, "\\u%04x", c);
            else if (c < 0x80) sb_putc(b, (char)c);
            else sb_putc(b, (char)c);
            break;
        }
    }
    sb_putc(b, '"');
}

static void sb_jid(Sb *b, const JVal *id) {
    if (!id || id->k == JV_NULL) sb_puts(b, "null");
    else if (id->k == JV_STR) sb_jstr(b, id->s);
    else if (id->k == JV_NUM) sb_printf(b, "%lld", id->inum);
    else sb_puts(b, "null");
}

static void lsp_send(Lsp *L, const char *body) {
    (void)L;
    printf("Content-Length: %zu\r\n\r\n%s", strlen(body), body);
    fflush(stdout);
}

static void send_result(Lsp *L, const JVal *id, const char *result) {
    Sb b;

    sb_init(&b);
    sb_puts(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    sb_jid(&b, id);
    sb_puts(&b, ",\"result\":");
    sb_puts(&b, result ? result : "null");
    sb_puts(&b, "}");
    lsp_send(L, sb_str(&b));
    sb_free(&b);
}

static void send_error(Lsp *L, const JVal *id, int code, const char *msg) {
    Sb b;

    sb_init(&b);
    sb_puts(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    sb_jid(&b, id);
    sb_printf(&b, ",\"error\":{\"code\":%d,\"message\":", code);
    sb_jstr(&b, msg);
    sb_puts(&b, "}}");
    lsp_send(L, sb_str(&b));
    sb_free(&b);
}

static void send_notify(Lsp *L, const char *method, const char *params) {
    Sb b;

    sb_init(&b);
    sb_puts(&b, "{\"jsonrpc\":\"2.0\",\"method\":");
    sb_jstr(&b, method);
    sb_puts(&b, ",\"params\":");
    sb_puts(&b, params ? params : "{}");
    sb_putc(&b, '}');
    lsp_send(L, sb_str(&b));
    sb_free(&b);
}

/* ---- document store and positions --------------------------------------- */

static Doc *find_doc(Lsp *L, const char *uri) {
    for (size_t i = 0; i < L->ndocs; i++)
        if (strcmp(L->docs[i].uri, uri) == 0)
            return &L->docs[i];
    return NULL;
}

static void doc_free(Doc *d) {
    free(d->uri);
    free(d->path);
    free(d->text);
    for (size_t i = 0; i < d->syms.n; i++) {
        free(d->syms.v[i].name);
        free(d->syms.v[i].kind);
        free(d->syms.v[i].sig);
        free(d->syms.v[i].doc);
    }
    free(d->syms.v);
    for (size_t i = 0; i < d->nimports; i++) {
        free(d->imports[i].alias);
        free(d->imports[i].path);
    }
    free(d->imports);
}

static Doc *open_doc(Lsp *L, const char *uri, const char *text, long long ver) {
    Doc *d = find_doc(L, uri);

    if (!d) {
        if (L->ndocs == L->capdocs) {
            L->capdocs = L->capdocs ? L->capdocs * 2 : 8;
            L->docs = xrealloc(L->docs, L->capdocs * sizeof *L->docs);
        }
        d = &L->docs[L->ndocs++];
        memset(d, 0, sizeof *d);
        d->uri = sdup0(uri);
        d->path = tool_uri_to_path(uri);
        if (!d->path) d->path = sdup0(uri);
    }
    free(d->text);
    d->text = sdup0(text);
    d->len = text ? strlen(text) : 0;
    d->version = ver;
    for (size_t i = 0; i < d->syms.n; i++) {
        free(d->syms.v[i].name);
        free(d->syms.v[i].kind);
        free(d->syms.v[i].sig);
        free(d->syms.v[i].doc);
    }
    d->syms.n = 0;
    for (size_t i = 0; i < d->nimports; i++) {
        free(d->imports[i].alias);
        free(d->imports[i].path);
    }
    d->nimports = 0;
    index_doc(d);
    return d;
}

static size_t offset_of(const char *text, size_t len, int line, int col) {
    size_t i = 0;
    int l = 0, c = 0;

    while (i < len && l < line) {
        if (text[i] == '\n') { l++; c = 0; } else c++;
        i++;
    }
    while (i < len && c < col && text[i] != '\n') { i++; c++; }
    return i;
}

static void linecol_of(const char *text, size_t len, size_t off, int *line, int *col) {
    size_t i = 0;
    int l = 0, c = 0;

    if (off > len) off = len;
    while (i < off) {
        if (text[i] == '\n') { l++; c = 0; } else if (text[i] != '\r') c++;
        i++;
    }
    *line = l;
    *col = c;
}

static void range_json(Sb *b, const Doc *d, size_t lo, size_t hi) {
    int l1, c1, l2, c2;

    linecol_of(d->text, d->len, lo, &l1, &c1);
    linecol_of(d->text, d->len, hi, &l2, &c2);
    if (l2 == l1 && c2 < c1) c2 = c1;
    sb_printf(b, "{\"start\":{\"line\":%d,\"character\":%d},\"end\":{\"line\":%d,\"character\":%d}}",
              l1, c1, l2, c2);
}

/* Find a token under a line/character position. */
static bool pos_token(const Doc *d, int line, int col, LTok *out, size_t *idx_opt) {
    LToks ts = lex_lsp(d->text, d->len);
    size_t off = offset_of(d->text, d->len, line, col);

    for (size_t i = 0; i < ts.n; i++) {
        LTok *t = &ts.v[i];

        if (t->k == LT_DOC || t->k == LT_COMMENT)
            continue;
        if (off >= t->lo && off < t->hi) {
            if (out) *out = *t;
            if (idx_opt) *idx_opt = i;
            free(ts.v);
            return true;
        }
        if (off == t->hi && t->k != LT_PUNCT) {
            if (out) *out = *t;
            if (idx_opt) *idx_opt = i;
            free(ts.v);
            return true;
        }
    }
    free(ts.v);
    return false;
}

static bool token_at_uri(Lsp *L, const char *uri, const JVal *pos, Doc **out_d,
                         LTok *out_t) {
    Doc *d = find_doc(L, uri);
    int line, col;

    if (!d || !pos) return false;
    line = (int)jv_int(jv_get(pos, "line"), 0);
    col = (int)jv_int(jv_get(pos, "character"), 0);
    if (!pos_token(d, line, col, out_t, NULL))
        return false;
    if (out_d) *out_d = d;
    return true;
}

static LSym *doc_find_sym(Doc *d, const char *name) {
    for (size_t i = 0; i < d->syms.n; i++)
        if (strcmp(d->syms.v[i].name, name) == 0)
            return &d->syms.v[i];
    return NULL;
}

static LImport *doc_import(Doc *d, const char *alias) {
    for (size_t i = 0; i < d->nimports; i++)
        if (d->imports[i].alias && strcmp(d->imports[i].alias, alias) == 0)
            return &d->imports[i];
    return NULL;
}

/* ---- diagnostics via the compiler --------------------------------------- */

static void shell_quote(Sb *b, const char *s) {
    sb_putc(b, '\'');
    for (; s && *s; s++) {
        if (*s == '\'') sb_puts(b, "'\\''");
        else sb_putc(b, *s);
    }
    sb_putc(b, '\'');
}

static void publish_diagnostics(Lsp *L, Doc *d) {
    char tmpdir[256], tmp[512];
    const char *slash = strrchr(d->path, '/');
    char *dir;
    FILE *tmpf, *p;
    Sb params, diags;
    int ch;

    snprintf(tmpdir, sizeof tmpdir, "/tmp/craft-lsp-%ld", (long)getpid());
    (void)tool_mkdirs(tmpdir);
    if (slash) {
        dir = sdup(d->path, (size_t)(slash - d->path));
    } else {
        dir = sdup0(".");
    }
    snprintf(tmp, sizeof tmp, "%s/.craft_lsp_%ld_%u.craft", dir, (long)getpid(), ++L->tmpseq);
    free(dir);
    tmpf = fopen(tmp, "wb");
    if (!tmpf) {
        (void)snprintf(tmp, sizeof tmp, "/tmp/craft_lsp_%ld_%u.craft",
                       (long)getpid(), ++L->tmpseq);
        tmpf = fopen(tmp, "wb");
    }
    if (!tmpf)
        return;
    fwrite(d->text, 1, d->len, tmpf);
    fclose(tmpf);

    {
        Sb cmd;

        sb_init(&cmd);
        shell_quote(&cmd, L->argv0 ? L->argv0 : "craft");
        sb_puts(&cmd, " --json check --sci-dir ");
        shell_quote(&cmd, tmpdir);
        sb_putc(&cmd, ' ');
        shell_quote(&cmd, tmp);
        sb_puts(&cmd, " 2>/dev/null");
        p = popen(sb_str(&cmd), "r");
        sb_free(&cmd);
    }
    sb_init(&diags);
    sb_putc(&diags, '[');
    if (p) {
        char line[8192];
        bool first = true;

        while (fgets(line, sizeof line, p)) {
            JVal *v;
            const JVal *code, *sev, *msg, *span;
            long long ln, col;
            const char *lv;
            int ssev = 1;

            size_t ll = strlen(line);

            if (!ll) continue;
            v = jv_parse(line, ll);
            if (!v) continue;
            code = jv_get(v, "code");
            sev = jv_get(v, "severity");
            msg = jv_get(v, "message");
            span = jv_get(v, "span");
            if (!span || !jv_get(span, "line")) {
                jv_free(v);
                continue;
            }
            ln = jv_int(jv_get(span, "line"), 1);
            col = jv_int(jv_get(span, "col"), 1);
            lv = jv_str(sev, "error");
            if (strcmp(lv, "warning") == 0) ssev = 2;
            else if (strcmp(lv, "note") == 0) ssev = 3;
            if (!first) sb_putc(&diags, ',');
            first = false;
            sb_puts(&diags, "{\"range\":{\"start\":{\"line\":");
            sb_printf(&diags, "%lld,\"character\":", ln > 0 ? ln - 1 : 0);
            sb_printf(&diags, "%lld},\"end\":{\"line\":", col > 0 ? col - 1 : 0);
            sb_printf(&diags, "%lld,\"character\":", ln > 0 ? ln - 1 : 0);
            sb_printf(&diags, "%lld}},\"severity\":%d,\"source\":\"craft\",\"message\":",
                      col > 0 ? col : 1, ssev);
            sb_jstr(&diags, jv_str(msg, ""));
            if (code && code->k == JV_STR) {
                sb_puts(&diags, ",\"code\":");
                sb_jstr(&diags, code->s);
            }
            sb_puts(&diags, "}");
            jv_free(v);
        }
        pclose(p);
    }
    sb_putc(&diags, ']');
    remove(tmp);

    sb_init(&params);
    sb_puts(&params, "{\"uri\":");
    sb_jstr(&params, d->uri);
    sb_puts(&params, ",\"diagnostics\":");
    sb_puts(&params, sb_str(&diags));
    sb_puts(&params, "}");
    send_notify(L, "textDocument/publishDiagnostics", sb_str(&params));
    sb_free(&params);
    sb_free(&diags);
    ch = 0;
    (void)ch;
}

/* ---- request handlers ---------------------------------------------------- */

static void handle_document_symbol(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    Doc *d = uri ? find_doc(L, uri) : NULL;
    Sb b;

    if (!d) {
        send_result(L, id, "[]");
        return;
    }
    sb_init(&b);
    sb_putc(&b, '[');
    for (size_t i = 0; i < d->syms.n; i++) {
        LSym *s = &d->syms.v[i];
        if (strcmp(s->kind, "field") == 0 || strcmp(s->kind, "variant") == 0)
            continue;
        if (i) sb_putc(&b, ',');
        sb_puts(&b, "{\"name\":");
        sb_jstr(&b, s->name);
        sb_printf(&b, ",\"kind\":%d,\"range\":", s->symkind);
        range_json(&b, d, s->lo, s->hi);
        sb_puts(&b, ",\"selectionRange\":");
        range_json(&b, d, s->lo, s->hi);
        sb_puts(&b, ",\"children\":[]}");
    }
    sb_putc(&b, ']');
    send_result(L, id, sb_str(&b));
    sb_free(&b);
}

static void send_location_result(Lsp *L, const JVal *id, Doc *d, LSym *s) {
    Sb b;

    if (!s) {
        send_result(L, id, "null");
        return;
    }
    sb_init(&b);
    sb_puts(&b, "{\"uri\":");
    sb_jstr(&b, d->uri);
    sb_puts(&b, ",\"range\":");
    range_json(&b, d, s->lo, s->hi);
    sb_putc(&b, '}');
    send_result(L, id, sb_str(&b));
    sb_free(&b);
}

static LSym *resolve_symbol(Lsp *L, Doc **dio, LTok *tok, const char *uri,
                            const JVal *pos, Doc **outd) {
    Doc *d;
    LTok prev;

    (void)dio;
    d = find_doc(L, uri);
    LToks ts;
    size_t idx = 0;
    LSym *s;

    if (!d) return NULL;
    if (!token_at_uri(L, uri, pos, NULL, tok))
        return NULL;
    /* Find the token before this one cheaply for alias.member. */
    ts = lex_lsp(d->text, d->len);
    for (size_t i = 0; i < ts.n; i++)
        if (ts.v[i].lo == tok->lo) { idx = i; break; }
    memset(&prev, 0, sizeof prev);
    for (size_t i = idx; i > 0; i--)
        if (ts.v[i - 1].k != LT_DOC && ts.v[i - 1].k != LT_COMMENT) {
            prev = ts.v[i - 1];
            break;
        }
    free(ts.v);
    if (ltok_word(&prev, ".")) {
        LToks t2 = lex_lsp(d->text, d->len);
        LTok qual;

        memset(&qual, 0, sizeof qual);
        for (size_t i = 0; i < t2.n; i++)
            if (t2.v[i].lo == prev.lo) {
                for (size_t k = i; k > 0; k--)
                    if (t2.v[k - 1].k == LT_IDENT || t2.v[k - 1].k == LT_KEYWORD) {
                        qual = t2.v[k - 1];
                        break;
                    }
                break;
            }
        free(t2.v);
        if (qual.p) {
            char *qn = sdup(qual.p, qual.n);
            LImport *im = doc_import(d, qn);
            LSym *r = NULL;

            if (im) {
                size_t len = 0;
                char *txt = tool_read_file(im->path, &len);

                if (txt) {
                    Doc tmp;
                    char *uri2 = tool_path_to_uri(im->path);

                    memset(&tmp, 0, sizeof tmp);
                    tmp.uri = uri2;
                    tmp.path = sdup0(im->path);
                    tmp.text = txt;
                    tmp.len = len;
                    index_doc(&tmp);
                    {
                        char *nn = sdup(tok->p, tok->n);
                        LSym *hit = doc_find_sym(&tmp, nn);

                        if (hit) {
                            if (outd) {
                                /* Keep the temporary doc alive by adding it
                                   to the LSP table if not already present. */
                                Doc *existing = find_doc(L, uri2);
                                if (existing) {
                                    *outd = existing;
                                    r = doc_find_sym(existing, nn);
                                } else {
                                    Doc *nd = open_doc(L, uri2, txt, 0);
                                    *outd = nd;
                                    r = doc_find_sym(nd, nn);
                                }
                            }
                        }
                        free(nn);
                    }
                    if (!outd) {
                        /* caller wants no doc side effect */
                    }
                    free(uri2);
                    tmp.uri = NULL;
                    free(tmp.path);
                    free(txt);
                }
                free(qn);
                if (r) return r;
                return NULL;
            }
            free(qn);
        }
    }
    {
        char *nn = sdup(tok->p, tok->n);
        s = doc_find_sym(d, nn);
        free(nn);
    }
    if (outd) *outd = d;
    return s;
}

static void handle_definition(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const JVal *pos = jv_get(params, "position");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    Doc *d = NULL;
    LTok t;
    LSym *s;

    if (!uri) { send_result(L, id, "null"); return; }
    s = resolve_symbol(L, &d, &t, uri, pos, &d);
    send_location_result(L, id, d, s);
}

static void handle_hover(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const JVal *pos = jv_get(params, "position");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    Doc *d = NULL;
    LTok t;
    LSym *s;
    Sb b;

    if (!uri || !token_at_uri(L, uri, pos, NULL, &t)) {
        send_result(L, id, "null");
        return;
    }
    s = resolve_symbol(L, &d, &t, uri, pos, &d);
    if (!s) {
        char *nm = sdup(t.p, t.n);
        static const struct { const char *n; int sz; int al; } prims[] = {
            {"bool", 1, 1}, {"i8", 1, 1}, {"u8", 1, 1}, {"i16", 2, 2},
            {"u16", 2, 2}, {"i32", 4, 4}, {"u32", 4, 4}, {"i64", 8, 8},
            {"u64", 8, 8}, {"isize", 8, 8}, {"usize", 8, 8},
            {"f32", 4, 4}, {"f64", 8, 8}, {"char", 4, 4}, {NULL, 0, 0}
        };
        for (int i = 0; prims[i].n; i++) {
            if (strcmp(prims[i].n, nm) == 0) {
                sb_init(&b);
                sb_puts(&b, "{\"contents\":{\"kind\":\"markdown\",\"value\":");
                {
                    Sb v;
                    sb_init(&v);
                    sb_printf(&v, "```craft\n%s\n```\n\nsize %d, align %d",
                              nm, prims[i].sz, prims[i].al);
                    sb_jstr(&b, sb_str(&v));
                    sb_free(&v);
                }
                sb_puts(&b, "}}");
                send_result(L, id, sb_str(&b));
                sb_free(&b);
                free(nm);
                return;
            }
        }
        free(nm);
        send_result(L, id, "null");
        return;
    }
    sb_init(&b);
    sb_puts(&b, "{\"contents\":{\"kind\":\"markdown\",\"value\":");
    {
        Sb v;
        sb_init(&v);
        sb_puts(&v, "```craft\n");
        sb_puts(&v, s->sig);
        sb_puts(&v, "\n```");
        if (s->doc && s->doc[0]) {
            sb_puts(&v, "\n\n");
            sb_puts(&v, s->doc);
        }
        sb_jstr(&b, sb_str(&v));
        sb_free(&v);
    }
    sb_puts(&b, "}}");
    send_result(L, id, sb_str(&b));
    sb_free(&b);
}

static void completion_add(Sb *items, bool *first, const char *label, int kind,
                           const char *detail) {
    if (!*first) sb_putc(items, ',');
    *first = false;
    sb_puts(items, "{\"label\":");
    sb_jstr(items, label);
    sb_printf(items, ",\"kind\":%d", kind);
    if (detail && detail[0]) {
        sb_puts(items, ",\"detail\":");
        sb_jstr(items, detail);
    }
    sb_putc(items, '}');
}

static void handle_completion(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const JVal *pos = jv_get(params, "position");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    Doc *d = uri ? find_doc(L, uri) : NULL;
    Sb items;
    bool first = true;
    static const char *kw[] = {
        "fn", "pub", "struct", "enum", "union", "type", "use", "include",
        "const", "var", "return", "if", "else", "while", "for", "match",
        "requirement", "satisfy", "law", "theorem", "where", "unsafe",
        "ref", "mut", "own", "gc", "ptr", "i32", "i64", "u32", "u64",
        "usize", "bool", "str", "void", "Result", "Option", NULL
    };

    if (!d) { send_result(L, id, "{\"isIncomplete\":false,\"items\":[]}"); return; }
    sb_init(&items);
    sb_putc(&items, '[');
    for (size_t i = 0; i < d->syms.n; i++) {
        LSym *s = &d->syms.v[i];
        if (strcmp(s->kind, "field") == 0 || strcmp(s->kind, "variant") == 0)
            continue;
        completion_add(&items, &first, s->name, s->symkind, s->kind);
    }
    for (size_t i = 0; kw[i]; i++)
        completion_add(&items, &first, kw[i], 14, "keyword");
    sb_putc(&items, ']');
    {
        Sb out;

        sb_init(&out);
        sb_puts(&out, "{\"isIncomplete\":false,\"items\":");
        sb_puts(&out, sb_str(&items));
        sb_putc(&out, '}');
        send_result(L, id, sb_str(&out));
        sb_free(&out);
    }
    sb_free(&items);
    (void)pos;
}

typedef struct { Doc *d; size_t lo, hi; } Loc;

typedef struct { Loc *v; size_t n, cap; } Locs;

static void locs_add(Locs *l, Doc *d, size_t lo, size_t hi) {
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 16;
        l->v = xrealloc(l->v, l->cap * sizeof *l->v);
    }
    l->v[l->n++] = (Loc){ d, lo, hi };
}

static Locs occurrences(Lsp *L, Doc *base, const char *name) {
    Locs out = { 0 };
    Doc *ds[64];
    size_t nd = 0;

    ds[nd++] = base;
    for (size_t i = 0; i < base->nimports && nd < 64; i++) {
        size_t len = 0;
        char *txt = tool_read_file(base->imports[i].path, &len);

        if (txt) {
            const char *uri = NULL;
            Doc *d = NULL;

            for (size_t k = 0; k < L->ndocs; k++)
                if (strcmp(L->docs[k].path, base->imports[i].path) == 0) {
                    d = &L->docs[k];
                    break;
                }
            if (!d) {
                char *u = tool_path_to_uri(base->imports[i].path);

                d = open_doc(L, u, txt, 0);
                free(u);
            }
            if (d) ds[nd++] = d;
            free(txt);
            (void)uri;
        }
    }
    for (size_t di = 0; di < nd; di++) {
        Doc *d = ds[di];
        LToks ts = lex_lsp(d->text, d->len);

        for (size_t i = 0; i < ts.n; i++) {
            LTok *t = &ts.v[i];

            if ((t->k == LT_IDENT || t->k == LT_KEYWORD) &&
                t->n == strlen(name) && memcmp(t->p, name, t->n) == 0)
                locs_add(&out, d, t->lo, t->hi);
        }
        free(ts.v);
    }
    return out;
}

static void handle_references(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const JVal *pos = jv_get(params, "position");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    LTok t;
    char *nm;
    Locs ls;
    Sb b;

    if (!uri || !token_at_uri(L, uri, pos, NULL, &t)) {
        send_result(L, id, "[]");
        return;
    }
    nm = sdup(t.p, t.n);
    {
        Doc *d = find_doc(L, uri);
        ls = occurrences(L, d, nm);
    }
    sb_init(&b);
    sb_putc(&b, '[');
    for (size_t i = 0; i < ls.n; i++) {
        if (i) sb_putc(&b, ',');
        sb_puts(&b, "{\"uri\":");
        sb_jstr(&b, ls.v[i].d->uri);
        sb_puts(&b, ",\"range\":");
        range_json(&b, ls.v[i].d, ls.v[i].lo, ls.v[i].hi);
        sb_putc(&b, '}');
    }
    sb_putc(&b, ']');
    send_result(L, id, sb_str(&b));
    sb_free(&b);
    free(ls.v);
    free(nm);
}

static void handle_rename(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const JVal *pos = jv_get(params, "position");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    const char *newname = jv_str(jv_get(params, "newName"), NULL);
    LTok t;
    char *nm;
    Locs ls;
    Sb b;
    bool firstdoc;

    if (!uri || !newname || !*newname || !token_at_uri(L, uri, pos, NULL, &t)) {
        send_result(L, id, "null");
        return;
    }
    nm = sdup(t.p, t.n);
    {
        Doc *d = find_doc(L, uri);
        ls = occurrences(L, d, nm);
    }
    sb_init(&b);
    sb_puts(&b, "{\"changes\":{");
    firstdoc = true;
    for (size_t i = 0; i < ls.n; i++) {
        bool seen = false;
        for (size_t k = 0; k < i; k++)
            if (ls.v[k].d == ls.v[i].d) { seen = true; break; }
        if (seen) continue;
        if (!firstdoc) sb_putc(&b, ',');
        firstdoc = false;
        sb_jstr(&b, ls.v[i].d->uri);
        sb_puts(&b, ":[");
        {
            bool first = true;

            for (size_t k = i; k < ls.n; k++) {
                if (ls.v[k].d != ls.v[i].d) continue;
                if (!first) sb_putc(&b, ',');
                first = false;
                sb_puts(&b, "{\"range\":");
                range_json(&b, ls.v[k].d, ls.v[k].lo, ls.v[k].hi);
                sb_puts(&b, ",\"newText\":");
                sb_jstr(&b, newname);
                sb_putc(&b, '}');
            }
        }
        sb_putc(&b, ']');
    }
    sb_puts(&b, "}}");
    send_result(L, id, sb_str(&b));
    sb_free(&b);
    free(ls.v);
    free(nm);
}

static void handle_formatting(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    Doc *d = uri ? find_doc(L, uri) : NULL;
    char *out;
    size_t outlen = 0;
    char *err = NULL;
    Sb b;

    if (!d) { send_result(L, id, "[]"); return; }
    out = craft_fmt_source(d->path, d->text, d->len, &outlen, &err);
    if (!out) {
        send_result(L, id, "[]");
        return;
    }
    if (outlen == d->len && memcmp(out, d->text, d->len) == 0) {
        send_result(L, id, "[]");
        free(out);
        return;
    }
    sb_init(&b);
    sb_puts(&b, "[{\"range\":");
    range_json(&b, d, 0, d->len);
    sb_puts(&b, ",\"newText\":");
    sb_jstr(&b, out);
    sb_puts(&b, "}]");
    send_result(L, id, sb_str(&b));
    sb_free(&b);
    free(out);
}

static void handle_inlay(Lsp *L, const JVal *id, const JVal *params) {
    const JVal *td = jv_get(params, "textDocument");
    const char *uri = jv_str(jv_get(td, "uri"), NULL);
    const JVal *rg = jv_get(params, "range");
    Doc *d = uri ? find_doc(L, uri) : NULL;
    LToks ts;
    Sb b;
    bool first = true;

    if (!d) { send_result(L, id, "[]"); return; }
    ts = lex_lsp(d->text, d->len);
    sb_init(&b);
    sb_putc(&b, '[');
    for (size_t i = 0; i + 2 < ts.n; i++) {
        LTok *k = &ts.v[i];
        LTok *nm = &ts.v[i + 1];
        LTok *nx = &ts.v[i + 2];
        const char *ty = NULL;

        if (!((k->k == LT_IDENT && ltok_word(k, "const")) ||
              (k->k == LT_IDENT && ltok_word(k, "var"))))
            continue;
        if (nm->k != LT_IDENT || !ltok_word(nx, "="))
            continue;
        if (i + 3 >= ts.n)
            continue;
        if (rg) {
            const JVal *st = jv_get(rg, "start");
            int sl = (int)jv_int(jv_get(st, "line"), 0);
            if (nm->line < sl) continue;
        }
        {
            LTok *v = &ts.v[i + 3];
            if (v->k == LT_NUMBER)
                ty = memchr(v->p, '.', v->n) ? "f64" : "i32";
            else if (v->k == LT_STRING)
                ty = "str(static)";
            else if (ltok_word(v, "true") || ltok_word(v, "false"))
                ty = "bool";
            else if (v->n == 3 && v->p[0] == '\'')
                ty = "char";
        }
        if (!ty) continue;
        if (!first) sb_putc(&b, ',');
        first = false;
        sb_printf(&b, "{\"position\":{\"line\":%d,\"character\":%d},\"label\":",
                  nm->line, nm->col + (int)nm->n);
        {
            Sb l;
            sb_init(&l);
            sb_printf(&l, ": %s", ty);
            sb_jstr(&b, sb_str(&l));
            sb_free(&l);
        }
        sb_puts(&b, ",\"paddingLeft\":false}");
    }
    sb_putc(&b, ']');
    send_result(L, id, sb_str(&b));
    sb_free(&b);
    free(ts.v);
}

static void handle_workspace_symbol(Lsp *L, const JVal *id, const JVal *params) {
    const char *q = jv_str(jv_get(params, "query"), "");
    Sb b;
    bool first = true;

    sb_init(&b);
    sb_putc(&b, '[');
    for (size_t di = 0; di < L->ndocs; di++) {
        Doc *d = &L->docs[di];

        for (size_t i = 0; i < d->syms.n; i++) {
            LSym *s = &d->syms.v[i];

            if (strcmp(s->kind, "field") == 0 || strcmp(s->kind, "variant") == 0)
                continue;
            if (q && *q && !strstr(s->name, q))
                continue;
            if (!first) sb_putc(&b, ',');
            first = false;
            sb_puts(&b, "{\"name\":");
            sb_jstr(&b, s->name);
            sb_printf(&b, ",\"kind\":%d,\"location\":{\"uri\":", s->symkind);
            sb_jstr(&b, d->uri);
            sb_puts(&b, ",\"range\":");
            range_json(&b, d, s->lo, s->hi);
            sb_puts(&b, "}}");
        }
    }
    sb_putc(&b, ']');
    send_result(L, id, sb_str(&b));
    sb_free(&b);
}

/* ---- JSON-RPC framing ---------------------------------------------------- */

static char *read_message(size_t *out_len) {
    char line[512];
    long len = -1;

    while (fgets(line, sizeof line, stdin)) {
        size_t n = strlen(line);

        if ((n == 1 && line[0] == '\n') || (n == 2 && line[0] == '\r' && line[1] == '\n'))
            break;
        if (strncasecmp(line, "Content-Length:", 15) == 0)
            len = strtol(line + 15, NULL, 10);
    }
    if (len < 0)
        return NULL;
    {
        char *buf = xmalloc((size_t)len + 1);
        size_t got = 0;

        while (got < (size_t)len) {
            size_t r = fread(buf + got, 1, (size_t)len - got, stdin);

            if (r == 0)
                break;
            got += r;
        }
        buf[got] = '\0';
        *out_len = got;
        return buf;
    }
}

static void handle_change(Lsp *L, Doc *d, const JVal *params) {
    const JVal *changes = jv_get(params, "contentChanges");
    const JVal *last = NULL;

    if (!changes || changes->k != JV_ARR || changes->n == 0)
        return;
    last = changes->arr[changes->n - 1];
    if (!last) return;
    if (jv_get(last, "range")) {
        const JVal *rg = jv_get(last, "range");
        const JVal *st = jv_get(rg, "start");
        const JVal *en = jv_get(rg, "end");
        const char *nt = jv_str(jv_get(last, "text"), "");
        size_t lo = offset_of(d->text, d->len, (int)jv_int(jv_get(st, "line"), 0),
                              (int)jv_int(jv_get(st, "character"), 0));
        size_t hi = offset_of(d->text, d->len, (int)jv_int(jv_get(en, "line"), 0),
                              (int)jv_int(jv_get(en, "character"), 0));
        Sb b;

        if (hi < lo) hi = lo;
        sb_init(&b);
        sb_putn(&b, d->text, lo);
        sb_puts(&b, nt);
        sb_puts(&b, d->text + hi);
        open_doc(L, d->uri, sb_str(&b), (long long)jv_int(jv_get(jv_get(params, "textDocument"), "version"), 0));
        sb_free(&b);
    } else {
        open_doc(L, d->uri, jv_str(jv_get(last, "text"), ""),
                 (long long)jv_int(jv_get(jv_get(params, "textDocument"), "version"), 0));
    }
}

int cmd_lsp(Session *s) {
    Lsp L;
    char *msg;
    size_t msglen;

    memset(&L, 0, sizeof L);
    L.argv0 = s->opt->argv0;
    while ((msg = read_message(&msglen)) != NULL) {
        JVal *v = jv_parse(msg, msglen);
        const JVal *id;
        const char *method;
        const JVal *params;
        JVal *owned_params = NULL;

        free(msg);
        if (!v) continue;
        method = jv_str(jv_get(v, "method"), NULL);
        id = jv_get(v, "id");
        params = jv_get(v, "params");
        if (!method) {
            jv_free(v);
            continue;
        }
        if (params && params->k == JV_STR) {
            owned_params = jv_parse(params->s, strlen(params->s));
            params = owned_params;
        }
        if (strcmp(method, "initialize") == 0) {
            send_result(&L, id,
                "{\"capabilities\":{\"textDocumentSync\":1,\"hoverProvider\":true,"
                "\"definitionProvider\":true,\"documentSymbolProvider\":true,"
                "\"completionProvider\":{\"triggerCharacters\":[\".\",\":\"]},"
                "\"referencesProvider\":true,\"renameProvider\":true,"
                "\"documentFormattingProvider\":true,\"inlayHintProvider\":true,"
                "\"workspaceSymbolProvider\":true},\"serverInfo\":{\"name\":\"craft\",\"version\":\"0.1.0\"}}");
        } else if (strcmp(method, "initialized") == 0) {
            /* no response */
        } else if (strcmp(method, "shutdown") == 0) {
            send_result(&L, id, "null");
        } else if (strcmp(method, "exit") == 0) {
            jv_free(owned_params);
            jv_free(v);
            break;
        } else if (strcmp(method, "textDocument/didOpen") == 0) {
            const JVal *td = jv_get(params, "textDocument");
            const char *uri = jv_str(jv_get(td, "uri"), NULL);
            const char *text = jv_str(jv_get(td, "text"), "");

            if (uri) {
                Doc *d = open_doc(&L, uri, text, jv_int(jv_get(td, "version"), 0));
                publish_diagnostics(&L, d);
            }
        } else if (strcmp(method, "textDocument/didChange") == 0) {
            const JVal *td = jv_get(params, "textDocument");
            const char *uri = jv_str(jv_get(td, "uri"), NULL);
            Doc *d = uri ? find_doc(&L, uri) : NULL;

            if (d) {
                handle_change(&L, d, params);
                d = find_doc(&L, uri);
                if (d) publish_diagnostics(&L, d);
            }
        } else if (strcmp(method, "textDocument/didSave") == 0) {
            const JVal *td = jv_get(params, "textDocument");
            const char *uri = jv_str(jv_get(td, "uri"), NULL);
            Doc *d = uri ? find_doc(&L, uri) : NULL;

            if (d) publish_diagnostics(&L, d);
        } else if (strcmp(method, "textDocument/didClose") == 0) {
            const JVal *td = jv_get(params, "textDocument");
            const char *uri = jv_str(jv_get(td, "uri"), NULL);
            if (uri) {
                Sb p;

                sb_init(&p);
                sb_puts(&p, "{\"uri\":");
                sb_jstr(&p, uri);
                sb_puts(&p, ",\"diagnostics\":[]}");
                send_notify(&L, "textDocument/publishDiagnostics", sb_str(&p));
                sb_free(&p);
            }
        } else if (strcmp(method, "textDocument/definition") == 0) {
            handle_definition(&L, id, params);
        } else if (strcmp(method, "textDocument/hover") == 0) {
            handle_hover(&L, id, params);
        } else if (strcmp(method, "textDocument/documentSymbol") == 0) {
            handle_document_symbol(&L, id, params);
        } else if (strcmp(method, "textDocument/completion") == 0) {
            handle_completion(&L, id, params);
        } else if (strcmp(method, "textDocument/references") == 0) {
            handle_references(&L, id, params);
        } else if (strcmp(method, "textDocument/rename") == 0) {
            handle_rename(&L, id, params);
        } else if (strcmp(method, "textDocument/formatting") == 0) {
            handle_formatting(&L, id, params);
        } else if (strcmp(method, "textDocument/inlayHint") == 0) {
            handle_inlay(&L, id, params);
        } else if (strcmp(method, "workspace/symbol") == 0) {
            handle_workspace_symbol(&L, id, params);
        } else if (id) {
            if (strcmp(method, "$/cancelRequest") == 0)
                send_result(&L, id, "null");
            else
                send_error(&L, id, -32601, "method not found");
        }
        jv_free(owned_params);
        jv_free(v);
    }
    for (size_t i = 0; i < L.ndocs; i++)
        doc_free(&L.docs[i]);
    free(L.docs);
    return 0;
}
