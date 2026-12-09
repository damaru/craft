#include "ct_int.h"

#include <stdio.h>
#include <string.h>

#include "sema/sema.h"
#include "srcmap.h"

static int bi_error(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *msg = call->nargs ? call->args[0] : NULL;

    (void)out;
    if (!msg || msg->k != CV_STR) {
        ct_trap(cx, 601, call->pos, "error() needs a string");
        return 1;
    }
    ct_trap(cx, 601, call->pos, "%.*s", (int)msg->as.s.n, msg->as.s.p);
    return 1;
}

static int bi_file(CtCtx *cx, const CtCall *call, CtVal *out) {
    const char *path = srcmap_path(cx->sema->map, call->pos.file);

    (void)call;
    out->k = CV_STR;
    out->as.s.p = path ? path : "";
    out->as.s.n = path ? strlen(path) : 0;
    return 0;
}

static int bi_line(CtCtx *cx, const CtCall *call, CtVal *out) {
    const char *text = srcmap_text(cx->sema->map, call->pos.file, NULL);
    uint32_t line = 1;

    (void)cx;
    if (text)
        for (uint32_t i = 0; i < call->pos.off && text[i]; i++)
            if (text[i] == '\n')
                line++;
    out->k = CV_INT;
    out->bits = 32;
    out->sgn = false;
    out->as.i = line;
    return 0;
}

static int bi_eval(CtCtx *cx, const CtCall *call, CtVal *out) {
    if (!call->nargs) {
        ct_trap(cx, 601, call->pos, "eval() needs an argument");
        return 1;
    }
    *out = *call->args[0];
    return 0;
}

void ct_register_builtins(void) {
    (void)ct_register_intrinsic("", "eval", bi_eval);
    (void)ct_register_intrinsic("", "error", bi_error);
    (void)ct_register_intrinsic("", "file", bi_file);
    (void)ct_register_intrinsic("", "line", bi_line);
}
