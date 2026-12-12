#include "ct_int.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "sema/sema.h"

void ct_trap(CtCtx *cx, unsigned code, Pos at, const char *fmt, ...) {
    va_list ap;
    char msg[512];
    DiagId id;

    if (cx->trapping)
        return;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    /* A recoverable attempt (std/meta `try_eval`, ISS-147): the trap becomes
       data instead of a diagnostic.  The attempt unwinds to ct_catch_end, which
       puts cx->trapping back.  Fuel and depth exhaustion do not come here --
       they report E600 directly -- so they can never be recovered. */
    if (cx->ncatches > 0 && code != 600) {
        struct CtCatch *k = &cx->catches[cx->ncatches - 1];

        if (!k->failed) {
            snprintf(k->msg, sizeof k->msg, "%s", msg);
            k->failed = true;
        }
        cx->trapping = true;
        return;
    }
    cx->trapping = true;
    id = diag_add(cx->sema->diags, SEV_ERROR, code ? code : 601, at, "%s", msg);
    for (uint32_t i = 0; i < cx->nframes; i++) {
        HirDef *fn = cx->frames[i].fn;

        diag_note(cx->sema->diags, id, cx->frames[i].call, "in @%s",
                  fn ? intern_str(cx->sema->in, fn->name, NULL) : "?");
    }
}

/* ---- recovery (ISS-147) ---- */

bool ct_catch_begin(CtCtx *cx) {
    struct CtCatch *k;

    if (!cx)
        return false;
    if (cx->ncatches == cx->capcatches) {
        uint32_t cap = cx->capcatches ? cx->capcatches * 2 : 4;
        struct CtCatch *v = arena_alloc(cx->sema->arena, cap * sizeof *v);

        if (cx->ncatches)
            memcpy(v, cx->catches, cx->ncatches * sizeof *v);
        cx->catches = v;
        cx->capcatches = cap;
    }
    k = &cx->catches[cx->ncatches++];
    memset(k, 0, sizeof *k);
    k->nerr0 = diags_count(cx->sema->diags, SEV_ERROR);
    k->trapping0 = cx->trapping;
    k->mark = ct_bind_mark(cx);
    k->block = cx->block;
    k->scope = cx->scope;
    k->fn = cx->fn;
    k->ret = cx->ret;
    k->returned = cx->returned;
    k->broke = cx->broke;
    k->continued = cx->continued;
    k->seq = cx->seq;
    return true;
}

int ct_catch_end(CtCtx *cx, int rc) {
    struct CtCatch *k;
    size_t nerr;

    if (!cx || cx->ncatches == 0)
        return -1;
    k = &cx->catches[--cx->ncatches];
    nerr = diags_count(cx->sema->diags, SEV_ERROR);

    /* The attempt's bindings and control state are gone: the macro continues
       from where it was, with nothing the failed branch bound or returned. */
    ct_bind_release(cx, k->mark);
    cx->block = k->block;
    cx->scope = k->scope;
    cx->fn = k->fn;
    cx->ret = k->ret;
    cx->returned = k->returned;
    cx->broke = k->broke;
    cx->continued = k->continued;
    cx->seq = k->seq;

    /* A diagnostic the compiler raised during the attempt is not ours to
       swallow: E600 (fuel or depth), a type error, a category mismatch.  Leave
       cx->trapping set so the unwind continues and the compile fails. */
    if (nerr > k->nerr0) {
        cx->trapping = true;
        return -1;
    }

    cx->trapping = k->trapping0;
    if (k->failed || rc) {
        snprintf(cx->last_error, sizeof cx->last_error, "%s",
                 k->failed ? k->msg : "compile-time evaluation failed");
        cx->has_last_error = true;
        return 1;
    }
    return 0;
}
