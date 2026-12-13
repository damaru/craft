#include "diag_int.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "json.h"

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
    Diag *e = &d->v[d->n];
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
DiagId diag_last(const Diags *d) {
    return d && d->n ? (DiagId)(d->n - 1) : DIAG_NONE;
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

static void json_span(FILE *out, const SrcMap *m, Pos at) {
    LineCol lc = srcmap_linecol(m, at);
    const char *path = srcmap_path(m, at.file);

    fputs("{\"file\":\"", out);
    json_escape(out, path);
    fprintf(out, "\",\"line\":%u,\"col\":%u}", (unsigned)lc.line, (unsigned)lc.col);
}

static void print_json(FILE *out, Diags *d, const Diag *e) {
    if (e->lint >= 0)
        fprintf(out, "{\"code\":null,\"lint\":\"%s\",\"severity\":\"%s\",\"message\":\"",
                lint_name((LintId)e->lint), sevname(e->sev));
    else
        fprintf(out, "{\"code\":\"E%03u\",\"severity\":\"%s\",\"message\":\"",
                e->code, sevname(e->sev));
    json_escape(out, e->msg);
    fputs("\",\"span\":", out);
    json_span(out, d->m, e->at);
    fputs(",\"notes\":[", out);
    for (size_t i = 0; i < e->nnotes; i++) {
        if (i)
            fputc(',', out);
        fputs("{\"message\":\"", out);
        json_escape(out, e->notes[i].msg);
        fputs("\",\"span\":", out);
        json_span(out, d->m, e->notes[i].at);
        fputc('}', out);
    }
    fputs("],\"fix\":", out);
    if (e->fix.set) {
        LineCol from = srcmap_linecol(d->m, e->fix.from);
        LineCol to = srcmap_linecol(d->m, e->fix.to);
        fputs("{\"message\":\"", out);
        json_escape(out, e->fix.msg ? e->fix.msg : "");
        fputs("\",\"span\":", out);
        json_span(out, d->m, e->fix.from);
        fprintf(out, ",\"end\":{\"line\":%u,\"col\":%u},\"replacement\":\"",
                (unsigned)to.line, (unsigned)to.col);
        json_escape(out, e->fix.repl ? e->fix.repl : "");
        fputs("\"}", out);
        (void)from;
    } else {
        fputs("null", out);
    }
    fputs("}\n", out);
}

static void print_human(FILE *out, Diags *d, const Diag *e) {
    LineCol lc = srcmap_linecol(d->m, e->at);
    const char *path = srcmap_path(d->m, e->at.file);

    if (e->lint >= 0)
        fprintf(out, "%s:%u:%u: %s: [%s]: %s\n", path, (unsigned)lc.line,
                (unsigned)lc.col, sevname(e->sev), lint_name((LintId)e->lint), e->msg);
    else
        fprintf(out, "%s:%u:%u: %s: E%03u: %s\n", path, (unsigned)lc.line,
                (unsigned)lc.col, sevname(e->sev), e->code, e->msg);

    for (size_t i = 0; i < e->nnotes; i++) {
        LineCol n = srcmap_linecol(d->m, e->notes[i].at);
        const char *np = srcmap_path(d->m, e->notes[i].at.file);
        fprintf(out, "  %s:%u:%u: note: %s\n", np, (unsigned)n.line,
                (unsigned)n.col, e->notes[i].msg);
    }

    if (e->fix.set) {
        LineCol from = srcmap_linecol(d->m, e->fix.from);
        LineCol to = srcmap_linecol(d->m, e->fix.to);
        /* The replacement span may belong to another file than the
           diagnostic: a fix-it for a use of a name declared elsewhere points
           at the declaration.  Print the path of the span, not the path of
           the diagnostic. */
        const char *fpath = srcmap_path(d->m, e->fix.from.file);

        fprintf(out, "  %s:%u:%u: fix: %s (replace %u:%u..%u:%u with \"%s\")\n",
                fpath, (unsigned)from.line, (unsigned)from.col,
                e->fix.msg ? e->fix.msg : "",
                (unsigned)from.line, (unsigned)from.col,
                (unsigned)to.line, (unsigned)to.col,
                e->fix.repl ? e->fix.repl : "");
    }
}

static int cmp_ptr(const void *pa, const void *pb) {
    const Diag *const *a = pa;
    const Diag *const *b = pb;

    return cmp(*a, *b);
}

/* Prints in source order without permuting d->v.  A DiagId is an index into
   d->v, so sorting the array in place silently re-points every id a caller
   saved before the print: diag_note(d, id, ...) after diags_print attached the
   note to whichever diagnostic had moved into that slot. */
void diags_print(Diags *d, FILE *out, bool json) {
    const Diag **ord;

    if (d->n == 0)
        return;
    ord = xmalloc(d->n * sizeof *ord);
    for (size_t i = 0; i < d->n; i++)
        ord[i] = &d->v[i];
    if (d->n > 1)
        qsort(ord, d->n, sizeof *ord, cmp_ptr);
    for (size_t i = 0; i < d->n; i++) {
        if (json)
            print_json(out, d, ord[i]);
        else
            print_human(out, d, ord[i]);
    }
    free((void *)ord);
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
