#include "ct_int.h"

#include <stdio.h>
#include <string.h>

#include "sema/sema.h"
#include "srcmap.h"
#include "syntax/ast.h"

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

/* Q153: file(), line(), meta.column() denote the outermost call in run-time
 * code of the expansion that produced them, or their own position when no
 * expansion produced them.  Inside a `comptime fn` body the frame records the
 * macro call node (its origin chain reaches the user's call); a call in
 * expanded run-time code carries its own origin on the AST node. */
Pos ct_call_site_pos(CtCtx *cx, const CtCall *call) {
    if (cx && cx->nframes > 0 && cx->frames[0].call_node)
        return node_call_pos(cx->sema->ast, cx->frames[0].call_node);
    if (cx && call && call->node)
        return node_call_pos(cx->sema->ast, call->node);
    return call ? call->pos : (Pos){ 0, 0 };
}

static int bi_file(CtCtx *cx, const CtCall *call, CtVal *out) {
    Pos at = ct_call_site_pos(cx, call);
    const char *path = srcmap_path(cx->sema->map, at.file);

    out->k = CV_STR;
    out->as.s.p = path ? path : "";
    out->as.s.n = path ? strlen(path) : 0;
    return 0;
}

static int bi_line(CtCtx *cx, const CtCall *call, CtVal *out) {
    Pos at = ct_call_site_pos(cx, call);
    const char *text = srcmap_text(cx->sema->map, at.file, NULL);
    uint32_t line = 1;

    if (text)
        for (uint32_t i = 0; i < at.off && text[i]; i++)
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
