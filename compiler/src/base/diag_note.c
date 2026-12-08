#include "diag_int.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static char *vfmt(const char *fmt, va_list ap) {
    va_list cp;
    int n;
    char *s;

    va_copy(cp, ap);
    n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0)
        n = 0;
    s = xmalloc((size_t)n + 1);
    s[0] = 0;
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    return s;
}

void diag_note(Diags *d, DiagId id, Pos at, const char *fmt, ...) {
    va_list ap;
    Diag *e;
    DiagNote *n;

    if (id == DIAG_NONE || id >= d->n)
        return;
    e = &d->v[id];
    if (e->nnotes == e->capnotes) {
        e->capnotes = e->capnotes ? e->capnotes * 2 : 2;
        e->notes = xrealloc(e->notes, e->capnotes * sizeof *e->notes);
    }
    va_start(ap, fmt);
    n = &e->notes[e->nnotes];
    n->at = at;
    n->msg = vfmt(fmt, ap);
    va_end(ap);
    e->nnotes++;
}

void diag_fix(Diags *d, DiagId id, Pos from, Pos to, const char *repl, const char *msg) {
    Diag *e;

    if (id == DIAG_NONE || id >= d->n)
        return;
    e = &d->v[id];
    if (e->fix.set) {
        free(e->fix.repl);
        free(e->fix.msg);
    }
    e->fix.set = true;
    e->fix.from = from;
    e->fix.to = to;
    e->fix.repl = NULL;
    e->fix.msg = NULL;
    if (repl) {
        size_t n = strlen(repl);
        e->fix.repl = xmalloc(n + 1);
        memcpy(e->fix.repl, repl, n + 1);
    }
    if (msg) {
        size_t n = strlen(msg);
        e->fix.msg = xmalloc(n + 1);
        memcpy(e->fix.msg, msg, n + 1);
    }
}
