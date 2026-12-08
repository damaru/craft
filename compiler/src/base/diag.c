#include "diag_int.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

Diags *diags_new(const SrcMap *m) {
    Diags *d = xcalloc(1, sizeof *d);
    d->m = m;
    for (size_t i = 0; i < LINT_COUNT; i++)
        d->lint[i] = lint_default((LintId)i);
    return d;
}

DiagId diag_add(Diags *d, Severity sev, unsigned code, Pos at, const char *fmt, ...) {
    va_list ap, cp;
    va_start(ap, fmt);
    va_copy(cp, ap);
    int n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0)
        n = 0;
    char *msg = xmalloc((size_t)n + 1);
    msg[0] = 0;
    vsnprintf(msg, (size_t)n + 1, fmt, ap);
    va_end(ap);
    if (d->n == d->cap) {
        d->cap = d->cap ? d->cap * 2 : 8;
        d->v = xrealloc(d->v, d->cap * sizeof *d->v);
    }
    struct Diag *e = &d->v[d->n];
    memset(e, 0, sizeof *e);
    e->sev = sev;
    e->code = code;
    e->at = at;
    e->seq = d->n;
    e->msg = msg;
    e->lint = -1;
    d->n++;
    return (DiagId)(d->n - 1);
}

size_t diags_count(const Diags *d, Severity sev) {
    size_t c = 0;
    for (size_t i = 0; i < d->n; i++)
        if (d->v[i].sev == sev)
            c++;
    return c;
}

static int cmp(const void *pa, const void *pb) {
    const Diag *a = pa, *b = pb;
    if (a->at.file != b->at.file)
        return a->at.file < b->at.file ? -1 : 1;
    if (a->at.off != b->at.off)
        return a->at.off < b->at.off ? -1 : 1;
    if (a->seq != b->seq)
        return a->seq < b->seq ? -1 : 1;
    return 0;
}

static const char *sevname(Severity s) {
    switch (s) {
    case SEV_ERROR: return "error";
    case SEV_WARNING: return "warning";
    default: return "note";
    }
}

static bool cont(unsigned char c, unsigned char lo, unsigned char hi) {
    return c >= lo && c <= hi;
}

static size_t utf8_len(const unsigned char *s) {
    unsigned char c = s[0];
    unsigned char lo = 0x80, hi = 0xbf;
    size_t n;

    if (c >= 0xc2 && c <= 0xdf) {
        n = 2;
    } else if (c >= 0xe0 && c <= 0xef) {
        n = 3;
        if (c == 0xe0)
            lo = 0xa0;
        else if (c == 0xed)
            hi = 0x9f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        n = 4;
        if (c == 0xf0)
            lo = 0x90;
        else if (c == 0xf4)
            hi = 0x8f;
    } else {
        return 0;
    }
    if (!cont(s[1], lo, hi))
        return 0;
    for (size_t i = 2; i < n; i++)
        if (!cont(s[i], 0x80, 0xbf))
            return 0;
    return n;
}

static void esc(FILE *out, const char *str) {
    const unsigned char *s = (const unsigned char *)str;

    for (; *s; s++) {
        unsigned char c = *s;
        if (c >= 0x80) {
            size_t n = utf8_len(s);
            if (!n) {
                fputs("\\ufffd", out);
                continue;
            }
            fwrite(s, 1, n, out);
            s += n - 1;
            continue;
        }
        switch (c) {
        case '"': fputs("\\\"", out); break;
        case '\\': fputs("\\\\", out); break;
        case '\n': fputs("\\n", out); break;
        case '\t': fputs("\\t", out); break;
        case '\r': fputs("\\r", out); break;
        default:
            if (c < 0x20)
                fprintf(out, "\\u%04x", (unsigned)c);
            else
                fputc(c, out);
        }
    }
}

static void print_json(FILE *out, const Diag *e, const char *path, LineCol lc) {
    fprintf(out, "{\"code\":\"E%03u\",\"severity\":\"%s\",\"message\":\"", e->code, sevname(e->sev));
    esc(out, e->msg);
    fputs("\",\"span\":{\"file\":\"", out);
    esc(out, path);
    fprintf(out, "\",\"line\":%u,\"col\":%u},\"notes\":[],\"fix\":null}\n",
            (unsigned)lc.line, (unsigned)lc.col);
}

void diags_print(Diags *d, FILE *out, bool json) {
    if (d->n > 1)
        qsort(d->v, d->n, sizeof *d->v, cmp);
    for (size_t i = 0; i < d->n; i++) {
        const Diag *e = &d->v[i];
        LineCol lc = srcmap_linecol(d->m, e->at);
        const char *path = srcmap_path(d->m, e->at.file);
        if (json)
            print_json(out, e, path, lc);
        else
            fprintf(out, "%s:%u:%u: %s: E%03u: %s\n", path, (unsigned)lc.line,
                    (unsigned)lc.col, sevname(e->sev), e->code, e->msg);
    }
}

void diags_free(Diags *d) {
    if (!d)
        return;
    for (size_t i = 0; i < d->n; i++) {
        free(d->v[i].msg);
        for (size_t k = 0; k < d->v[i].nnotes; k++)
            free(d->v[i].notes[k].msg);
        free(d->v[i].notes);
        free(d->v[i].fix.repl);
        free(d->v[i].fix.msg);
    }
    free(d->v);
    free(d);
}
