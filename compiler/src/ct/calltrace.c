#include "ct_int.h"

#include <stdarg.h>
#include <stdio.h>

#include "sema/sema.h"

void ct_trap(CtCtx *cx, unsigned code, Pos at, const char *fmt, ...) {
    va_list ap;
    char msg[512];
    DiagId id;

    if (cx->trapping)
        return;
    cx->trapping = true;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    id = diag_add(cx->sema->diags, SEV_ERROR, code ? code : 601, at, "%s", msg);
    for (uint32_t i = 0; i < cx->nframes; i++) {
        HirDef *fn = cx->frames[i].fn;

        diag_note(cx->sema->diags, id, cx->frames[i].call, "in @%s",
                  fn ? intern_str(cx->sema->in, fn->name, NULL) : "?");
    }
}
