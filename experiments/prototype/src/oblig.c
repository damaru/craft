/* oblig.c - obligation engine (M5). Predicate kinds are data here: the discharge loop indexes
 * the ops table by kind and calls through it. */
#include <stdlib.h>
#include <string.h>

#include "oblig.h"

void oblig_init(Engine *e)
{
    memset(e, 0, sizeof *e);
}

void oblig_free(Engine *e)
{
    free(e->ob);
    free(e->fail);
    memset(e, 0, sizeof *e);
}

void oblig_set_ops(Engine *e, PredKind k, const PredOps *ops)
{
    e->ops[k] = *ops;
}

int oblig_point(Engine *e)
{
    return e->npoint++;
}

int oblig_add(Engine *e, const Oblig *o)
{
    if (e->nob == e->capob) {
        int cap = e->capob ? e->capob * 2 : 64;
        Oblig *v = realloc(e->ob, (size_t)cap * sizeof *v);

        if (!v)
            abort();
        e->ob = v;
        e->capob = cap;
    }
    e->ob[e->nob] = *o;
    e->ob[e->nob].holds = 0;
    return e->nob++;
}

static Failure *new_failure(Engine *e)
{
    if (e->nfail == e->capfail) {
        int cap = e->capfail ? e->capfail * 2 : 16;
        Failure *v = realloc(e->fail, (size_t)cap * sizeof *v);

        if (!v)
            abort();
        e->fail = v;
        e->capfail = cap;
    }
    return &e->fail[e->nfail++];
}

int oblig_run(Engine *e)
{
    for (int i = 0; i < e->nob; i++) {
        Oblig *o = &e->ob[i];
        const PredOps *ops = &e->ops[o->pred.kind];
        Failure *f;

        if (!ops->discharge) {
            fprintf(stderr, "internal: no discharge procedure for predicate kind %d\n", (int)o->pred.kind);
            abort();
        }
        o->holds = ops->discharge(ops->cx, o);
        if (o->holds)
            continue;
        f = new_failure(e);
        memset(f, 0, sizeof *f);
        f->span = o->span;
        f->origin = o->origin;
        ops->report(ops->cx, o, f);
    }
    return e->nfail;
}

void fail_add(Failure *f, const char *label, const char *text)
{
    Detail *d;

    if (f->nd == FAIL_DETAILS)
        return;
    d = &f->d[f->nd++];
    snprintf(d->label, sizeof d->label, "%s", label);
    snprintf(d->text, sizeof d->text, "%s", text);
}

const char *origin_name(Origin o)
{
    switch (o) {
    case OR_BORROW: return "borrow";
    case OR_LAW: return "law";
    case OR_RANGE: return "range";
    }
    return "?";
}

/* The single printer of results: every failure in the same shape, then the notes of the
 * obligations that hold (laws print TESTED, never PROVED). */
int oblig_print(const Engine *e, FILE *out, FILE *err)
{
    for (int i = 0; i < e->nfail; i++) {
        const Failure *f = &e->fail[i];

        fprintf(err, "error[%s]: %s\n", f->code, f->title);
        fprintf(err, "  --> %s:%d:1\n", f->span.file, f->span.line);
        fprintf(err, "  obligation: %s\n", f->obligation);
        fprintf(err, "  origin:     %s\n", origin_name(f->origin));
        for (int k = 0; k < f->nd; k++)
            fprintf(err, "  %s: %s\n", f->d[k].label, f->d[k].text);
    }
    for (int i = 0; i < e->nob; i++) {
        const Oblig *o = &e->ob[i];

        if (out && o->holds && o->text[0])
            fprintf(out, "%s:%d: %s\n", o->span.file, o->span.line, o->text);
    }
    if (e->nfail)
        fprintf(err, "%d error(s)\n", e->nfail);
    return e->nfail;
}
