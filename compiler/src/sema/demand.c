#include "resolve.h"

#include <stdio.h>
#include <string.h>

#include "sema.h"

typedef struct DemandFrame { HirDef *def; Need need; } DemandFrame;

static DemandFrame stack_[256];
static uint32_t nstack;

static const char *need_name(Need n) {
    switch (n) {
    case NEED_DECLARED: return "declaration";
    case NEED_SIG: return "signature";
    case NEED_BODY: return "body";
    case NEED_VALUE: return "value";
    case NEED_TYPE: return "type";
    }
    return "?";
}

static bool have(const HirDef *d, Need n) {
    switch (n) {
    case NEED_DECLARED: return d->state != DS_DECLARED ? true : d->state == DS_DECLARED;
    case NEED_SIG: return d->state == DS_SIG_DONE || d->state == DS_BODY_DONE ||
                          d->state == DS_VALUE_DONE || d->state == DS_TYPE_DONE;
    case NEED_BODY: return d->state == DS_BODY_DONE || d->state == DS_VALUE_DONE;
    case NEED_VALUE: return d->state == DS_VALUE_DONE;
    case NEED_TYPE: return d->state == DS_TYPE_DONE;
    }
    return false;
}

static bool in_progress(const HirDef *d) {
    return d->state == DS_SIG_RESOLVING || d->state == DS_BODY_RESOLVING ||
           d->state == DS_EVALUATING || d->state == DS_TYPE_RESOLVING;
}

static void report_cycle(Sema *s, HirDef *d, Pos at) {
    char buf[512];
    size_t off = 0;

    off += (size_t)snprintf(buf + off, sizeof buf - off, "demand cycle:");
    for (uint32_t i = 0; i < nstack && off < sizeof buf; i++)
        off += (size_t)snprintf(buf + off, sizeof buf - off, " %s",
                                intern_str(s->in, stack_[i].def->name, NULL));
    if (off < sizeof buf)
        snprintf(buf + off, sizeof buf - off, " %s",
                 intern_str(s->in, d->name, NULL));
    sema_diag(s, SEV_ERROR, 606, at, 0, "%s", buf);
    d->state = DS_ERROR;
}

int demand(Sema *s, HirDef *d, Need need, Pos at) {
    int rc = 0;

    if (!d)
        return 0;
    if (have(d, need))
        return 0;
    if (in_progress(d)) {
        report_cycle(s, d, at);
        return 1;
    }
    if (nstack == 256) {
        sema_diag(s, SEV_ERROR, 606, at, 0, "demand nesting deeper than 256");
        return 1;
    }
    stack_[nstack].def = d;
    stack_[nstack].need = need;
    nstack++;

    switch (need) {
    case NEED_DECLARED:
        d->state = DS_DECLARED;
        break;
    case NEED_SIG:
        /* filled by resolve_pass1 (b23) */
        d->state = DS_SIG_DONE;
        break;
    case NEED_BODY:
        /* filled by resolve_pass2 (b24) */
        d->state = DS_BODY_DONE;
        break;
    case NEED_VALUE:
        if (s->hooks.eval_const)
            rc = s->hooks.eval_const(s, d, &d->as.cnst.cval);
        if (rc == 0)
            d->state = DS_VALUE_DONE;
        else
            d->state = DS_ERROR;
        break;
    case NEED_TYPE:
        d->state = DS_TYPE_RESOLVING;
        if (s->hooks.item_type)
            rc = s->hooks.item_type(s, d);
        if (rc == 0)
            d->state = DS_TYPE_DONE;
        else
            d->state = DS_ERROR;
        break;
    }
    nstack--;
    (void)need_name;
    return rc;
}
