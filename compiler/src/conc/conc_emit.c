#include "conc.h"

#include <stdio.h>

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "sir/intrin.h"

/* M9c: C99 emitters for structured concurrency SIR intrinsics
 * (IN_SCOPE_ENTER, IN_SCOPE_BARRIER, IN_SCOPE_TAKE_ERR, IN_TASK_START,
 * IN_TASK_JOIN, IN_TASK_CANCEL, IN_CHECKPOINT, IN_SLEEP, IN_SELECT).
 *
 * Emits real runtime calls against runtime/include/safec_thread.h
 * (sc_scope_t, sc_scope_enter, sc_scope_exit, sc_task_t, sc_task_start,
 * sc_task_join, sc_task_cancel, sc_checkpoint, sc_sleep_ms, sc_select)
 * and records CAP_THREAD in the unit summary so the linker selects the
 * configured thread binding (posix or single). */

static void emit_scope_enter(Emit *e, const SirCall *c, const char *dst) {
    const SirPlace *dp;
    const char *deadline = "0";

    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs > 0) {
        const char *t = emitx_operand(e, &c->u.call.args[0]);
        if (t && t[0])
            deadline = t;
    }
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_scope_enter");
    dp = lv_term_call_dest(c);
    if (emitx_place_present(dp) && dp->base == PB_LOCAL) {
        uint32_t slot = dp->id;
        em_printf(e, "sc_scope_enter(&sc_scope_%u, (uint64_t)(%s));", slot, deadline);
        if (dst && dst[0])
            em_printf(e, "(%s) = (size_t)(uintptr_t)&sc_scope_%u;", dst, slot);
    } else {
        uint32_t id = e->ntmp++;
        em_printf(e, "{ sc_scope_t sc_scope_tmp_%u = SC_SCOPE_INIT; sc_scope_enter(&sc_scope_tmp_%u, (uint64_t)(%s)); }",
                  id, id, deadline);
        if (dst && dst[0])
            em_printf(e, "(%s) = (size_t)0;", dst);
    }
}

static void emit_scope_barrier(Emit *e, const SirCall *c, const char *dst) {
    const char *tok;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_scope_exit");
    em_printf(e, "sc_scope_exit((sc_scope_t *)(uintptr_t)(%s));", tok ? tok : "0");
}

static void emit_scope_take_err(Emit *e, const SirCall *c, const char *dst) {
    const char *tok;

    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    em_printf(e, "(void)(%s);", tok ? tok : "0");
    if (dst && dst[0])
        em_printf(e, "(void)(%s);", dst);
}

static void emit_task_start(Emit *e, const SirCall *c, const char *dst) {
    const SirPlace *dp;
    const Type *dt;
    const char *tok;
    const char *thunk_fn = "(sc_task_fn)0";
    const char *thunk_env = "(void *)0";
    char env_buf[64];
    char fn_buf[64];

    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    if (c->u.call.nargs > 1) {
        const Type *op_ty = c->u.call.args[1].ty ? ty_prune(c->u.call.args[1].ty) : NULL;
        const char *op = emitx_operand(e, &c->u.call.args[1]);
        if (op && op_ty && (op_ty->kind == TY_FN || ty_is_closure(op_ty))) {
            uint32_t tid = e->ntmp++;
            const char *fdecl = em_type_decl(e, op_ty, "fn");

            cw_include(e->cw, "stdlib.h", true);
            cw_printf(e->cw, CW_HELPERS, "typedef struct { %s; } sc_task_env_%u;\n", fdecl, tid);
            cw_printf(e->cw, CW_HELPERS, "static void sc_task_thunk_%u(void *p) {\n", tid);
            cw_printf(e->cw, CW_HELPERS, "    sc_task_env_%u *te = (sc_task_env_%u *)p;\n", tid, tid);
            if (op_ty->kind == TY_FN) {
                cw_printf(e->cw, CW_HELPERS, "    if (te->fn) { (void)te->fn(); }\n");
            } else {
                const Type *ft = op_ty->elem ? ty_prune(op_ty->elem) : NULL;
                const Type *rt = (ft && ft->elem) ? ty_prune(ft->elem) : NULL;
                const char *rcty = (rt && !em_is_void(rt)) ? em_type_name(e, rt) : "void";
                if (rt && !em_is_void(rt))
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn.fn) { (void)((%s (*)(void *))te->fn.fn)(te->fn.env); }\n", rcty);
                else
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn.fn) { ((void (*)(void *))te->fn.fn)(te->fn.env); }\n");
            }
            cw_printf(e->cw, CW_HELPERS, "    free(te);\n}\n");

            em_printf(e, "sc_task_env_%u *sc_te_%u = (sc_task_env_%u *)malloc(sizeof(sc_task_env_%u));",
                      tid, tid, tid, tid);
            em_printf(e, "if (sc_te_%u) { sc_te_%u->fn = (%s); }", tid, tid, op);
            snprintf(fn_buf, sizeof fn_buf, "sc_task_thunk_%u", tid);
            snprintf(env_buf, sizeof env_buf, "(void *)sc_te_%u", tid);
            thunk_fn = fn_buf;
            thunk_env = env_buf;
        } else {
            em_printf(e, "(void)(%s);", op ? op : "0");
        }
    }
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_task_start");
    dp = lv_term_call_dest(c);
    dt = emitx_place_present(dp) ? emitx_place_type(e, dp) : NULL;
    if (emitx_place_present(dp) && dp->base == PB_LOCAL) {
        uint32_t slot = dp->id;
        em_printf(e, "(void)sc_task_start((sc_scope_t *)(uintptr_t)(%s), &sc_task_%u, %s, %s);",
                  tok ? tok : "0", slot, thunk_fn, thunk_env);
        if (dst && dst[0] && dt && em_is_int(dt))
            em_printf(e, "(%s) = (size_t)(uintptr_t)&sc_task_%u;", dst, slot);
    } else {
        uint32_t id = e->ntmp++;
        em_printf(e, "{ sc_task_t sc_task_tmp_%u = {{0}}; (void)sc_task_start((sc_scope_t *)(uintptr_t)(%s), &sc_task_tmp_%u, %s, %s); }",
                  id, tok ? tok : "0", id, thunk_fn, thunk_env);
        if (dst && dst[0] && dt && em_is_int(dt))
            em_printf(e, "(%s) = (size_t)0;", dst);
    }
}

static void emit_task_join(Emit *e, const SirCall *c, const char *dst) {
    const Type *dt;
    const char *t;

    if (!e || !e->cw || !c)
        return;
    t = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_task_join");
    dt = emitx_place_present(lv_term_call_dest(c))
             ? emitx_place_type(e, lv_term_call_dest(c))
             : NULL;
    if (dst && dst[0] && dt && em_is_int(dt))
        em_printf(e, "(%s) = sc_task_join((sc_task_t *)(uintptr_t)(%s));", dst, t ? t : "0");
    else
        em_printf(e, "(void)sc_task_join((sc_task_t *)(uintptr_t)(%s));", t ? t : "0");
}

static void emit_task_cancel(Emit *e, const SirCall *c, const char *dst) {
    const char *t;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    t = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_task_cancel");
    em_printf(e, "sc_task_cancel((sc_task_t *)(uintptr_t)(%s));", t ? t : "0");
}

static void emit_checkpoint(Emit *e, const SirCall *c, const char *dst) {
    const Type *dt;

    if (!e || !e->cw || !c)
        return;
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_checkpoint");
    dt = emitx_place_present(lv_term_call_dest(c))
             ? emitx_place_type(e, lv_term_call_dest(c))
             : NULL;
    if (dst && dst[0] && dt && em_is_int(dt))
        em_printf(e, "(%s) = sc_checkpoint();", dst);
    else
        em_printf(e, "(void)sc_checkpoint();");
}

static void emit_sleep(Emit *e, const SirCall *c, const char *dst) {
    const char *ms = "0";
    const Type *dt;

    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs > 0) {
        const char *t = emitx_operand(e, &c->u.call.args[0]);
        if (t && t[0])
            ms = t;
    }
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_sleep_ms");
    dt = emitx_place_present(lv_term_call_dest(c))
             ? emitx_place_type(e, lv_term_call_dest(c))
             : NULL;
    if (dst && dst[0] && dt && em_is_int(dt))
        em_printf(e, "(%s) = sc_sleep_ms((uint64_t)(%s));", dst, ms);
    else
        em_printf(e, "(void)sc_sleep_ms((uint64_t)(%s));", ms);
}

static void emit_select(Emit *e, const SirCall *c, const char *dst) {
    const char *tms = "0";
    const char *hto = "0";
    const char *hdf = "1";
    uint32_t nchan = 0;

    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs >= 3) {
        const char *a0 = emitx_operand(e, &c->u.call.args[0]);
        const char *a1 = emitx_operand(e, &c->u.call.args[1]);
        const char *a2 = emitx_operand(e, &c->u.call.args[2]);
        if (a0 && a0[0]) tms = a0;
        if (a1 && a1[0]) hto = a1;
        if (a2 && a2[0]) hdf = a2;
    }
    if (c->u.call.nargs > 3)
        nchan = (c->u.call.nargs - 3) / 2;
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_select");
    if (nchan > 0) {
        uint32_t id = e->ntmp++;
        uint32_t i;
        em_printf(e, "{ sc_select_arm sc_sa_%u[%u];", id, nchan);
        for (i = 0; i < nchan; i++) {
            const char *ak = emitx_operand(e, &c->u.call.args[3 + 2 * i]);
            const char *ch = emitx_operand(e, &c->u.call.args[3 + 2 * i + 1]);
            em_printf(e, "sc_sa_%u[%u].kind = (int)(%s); sc_sa_%u[%u].chan = (sc_chan_t *)(uintptr_t)(%s); sc_sa_%u[%u].buf = (void *)0; sc_sa_%u[%u].status = 0;",
                      id, i, ak ? ak : "0", id, i, ch ? ch : "0", id, i, id, i);
        }
        if (dst && dst[0])
            em_printf(e, "(%s) = (int32_t)sc_select(sc_sa_%u, (size_t)%u, (uint64_t)(%s), (int)(%s), (int)(%s)); }",
                      dst, id, nchan, tms, hto, hdf);
        else
            em_printf(e, "(void)sc_select(sc_sa_%u, (size_t)%u, (uint64_t)(%s), (int)(%s), (int)(%s)); }",
                      id, nchan, tms, hto, hdf);
    } else if (dst && dst[0]) {
        em_printf(e, "(%s) = (int32_t)sc_select((sc_select_arm *)0, (size_t)0, (uint64_t)(%s), (int)(%s), (int)(%s));",
                  dst, tms, hto, hdf);
    } else {
        em_printf(e, "(void)sc_select((sc_select_arm *)0, (size_t)0, (uint64_t)(%s), (int)(%s), (int)(%s));",
                  tms, hto, hdf);
    }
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
