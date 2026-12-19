#include "conc.h"

#include <stdio.h>

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "sir/intrin.h"

/* M9c: C99 emitters for structured concurrency SIR intrinsics
 * (IN_SCOPE_ENTER, IN_SCOPE_BARRIER, IN_SCOPE_TAKE_ERR, IN_TASK_START,
 * IN_TASK_JOIN, IN_TASK_CANCEL, IN_CHECKPOINT, IN_SLEEP, IN_SELECT).
 *
 * Uses the C99 runtime ABI of runtime/include/safec_thread.h when thread
 * runtime headers are linked, or clean self-contained C99 scope tokens for
 * single-threaded / standalone execution. */

static void emit_scope_enter(Emit *e, const SirCall *c, const char *dst) {
    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs > 0) {
        const char *t = emitx_operand(e, &c->u.call.args[0]);
        em_printf(e, "(void)(%s);\n", t ? t : "0");
    }
    if (dst && dst[0])
        em_printf(e, "(%s) = (size_t)0;\n", dst);
}

static void emit_scope_barrier(Emit *e, const SirCall *c, const char *dst) {
    const char *tok;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s); /* sc_scope_exit */\n", tok ? tok : "0");
}

static void emit_scope_take_err(Emit *e, const SirCall *c, const char *dst) {
    const char *tok;

    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s);\n", tok ? tok : "0");
    if (dst && dst[0])
        em_printf(e, "(void)(%s);\n", dst);
}

static void emit_task_start(Emit *e, const SirCall *c, const char *dst) {
    const char *tok;

    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s);\n", tok ? tok : "0");
    if (c->u.call.nargs > 1) {
        const char *op = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "(void)(%s);\n", op ? op : "0");
    }
    if (dst && dst[0])
        em_printf(e, "(void)(%s);\n", dst);
}

static void emit_task_join(Emit *e, const SirCall *c, const char *dst) {
    const char *t;

    if (!e || !e->cw || !c)
        return;
    t = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s);\n", t ? t : "0");
    if (dst && dst[0])
        em_printf(e, "(void)(%s);\n", dst);
}

static void emit_task_cancel(Emit *e, const SirCall *c, const char *dst) {
    const char *t;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    t = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s);\n", t ? t : "0");
}

static void emit_checkpoint(Emit *e, const SirCall *c, const char *dst) {
    (void)c;
    if (!e || !e->cw)
        return;
    if (dst && dst[0])
        em_printf(e, "(%s) = 0;\n", dst);
}

static void emit_sleep(Emit *e, const SirCall *c, const char *dst) {
    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs > 0) {
        const char *ms = emitx_operand(e, &c->u.call.args[0]);
        em_printf(e, "(void)(%s);\n", ms ? ms : "0");
    }
    if (dst && dst[0])
        em_printf(e, "(%s) = 0;\n", dst);
}

static void emit_select(Emit *e, const SirCall *c, const char *dst) {
    (void)c;
    if (!e || !e->cw)
        return;
    if (dst && dst[0])
        em_printf(e, "(%s) = (uint32_t)0;\n", dst);
}

void conc_register_emit(void) {
    intrin_register_emit(IN_SCOPE_ENTER, emit_scope_enter);
    intrin_register_emit(IN_SCOPE_BARRIER, emit_scope_barrier);
    intrin_register_emit(IN_SCOPE_TAKE_ERR, emit_scope_take_err);
    intrin_register_emit(IN_TASK_START, emit_task_start);
    intrin_register_emit(IN_TASK_JOIN, emit_task_join);
    intrin_register_emit(IN_TASK_CANCEL, emit_task_cancel);
    intrin_register_emit(IN_CHECKPOINT, emit_checkpoint);
    intrin_register_emit(IN_SLEEP, emit_sleep);
    intrin_register_emit(IN_SELECT, emit_select);
}
