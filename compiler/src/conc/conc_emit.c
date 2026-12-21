#include "conc.h"

#include <stdio.h>
#include <string.h>

#include "lower/emit_int.h"
#include "lower/mono.h"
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

static const Type *conc_arg_type(Emit *e, const SirOperand *arg) {
    const Type *t = arg ? ty_prune(lv_operand_ty(arg)) : NULL;

    if (!t && arg && lv_operand_place(arg))
        t = ty_prune(emitx_place_type(e, lv_operand_place(arg)));
    return t;
}

static const Type *task_result_type(Emit *e, const Type *task_ty) {
    const Type *t = task_ty ? ty_prune(task_ty) : NULL;

    if (t && e && e->mono)
        t = ty_prune(mono_ty(e->mono, t));
    if (t && t->kind == TY_ADT && t->n > 0)
        return ty_prune(t->kids[0]);
    return NULL;
}

static const Type *result_ok_type(Emit *e, const Type *res_ty) {
    const Type *t = res_ty ? ty_prune(res_ty) : NULL;

    if (t && e && e->mono)
        t = ty_prune(mono_ty(e->mono, t));
    if (t && t->kind == TY_ADT && t->n > 0)
        return ty_prune(t->kids[0]);
    return NULL;
}

static char *task_node_expr(Emit *e, const SirOperand *arg, const char *tmpname) {
    const Type *t = conc_arg_type(e, arg);
    const char *ex = arg ? emitx_operand(e, arg) : NULL;
    const Type *inner = NULL;
    const char *ct;

    if (!ex || !ex[0])
        ex = "0";
    if (t && (t->kind == TY_REF || t->kind == TY_MUT))
        inner = ty_prune(t->elem);
    else if (t && t->kind == TY_ADT)
        inner = t;
    if (inner && inner->kind == TY_ADT) {
        ct = em_type_name(e, inner);
        if (t->kind == TY_REF || t->kind == TY_MUT)
            return em_fmt(e, "((const %s *)(%s))->node", ct, ex);
        return em_fmt(e, "(%s).node", ex);
    }
    (void)tmpname;
    return em_fmt(e, "(%s)", ex);
}

static void emit_task_start(Emit *e, const SirCall *c, const char *dst) {
    const SirPlace *dp;
    const Type *dt, *rt;
    const char *tok;
    uint32_t tid = e ? e->ntmp++ : 0;
    const char *rname = NULL;
    const char *rdecl = NULL;

    if (!e || !e->cw || !c)
        return;
    tok = c->u.call.nargs > 0 ? emitx_operand(e, &c->u.call.args[0]) : "0";
    dp = lv_term_call_dest(c);
    dt = emitx_place_present(dp) ? emitx_place_type(e, dp) : NULL;
    rt = task_result_type(e, dt);
    if (rt && !em_is_void(rt)) {
        rname = em_type_name(e, rt);
        rdecl = em_type_decl(e, rt, "sc_r");
    }
    if (c->u.call.nargs > 1) {
        const Type *op_ty = conc_arg_type(e, &c->u.call.args[1]);
        const char *op = emitx_operand(e, &c->u.call.args[1]);
        if (op && op_ty && (op_ty->kind == TY_FN || ty_is_closure(op_ty))) {
            const char *fdecl = em_type_decl(e, op_ty, "fn");
            char fn_buf[64], env_buf[64];

            cw_include(e->cw, "stdlib.h", true);
            cw_include(e->cw, "string.h", true);
            cw_printf(e->cw, CW_HELPERS, "typedef struct { %s; sc_task_box_t *box; } sc_task_env_%u;\n",
                      fdecl, tid);
            cw_printf(e->cw, CW_HELPERS, "static void sc_task_thunk_%u(void *p) {\n", tid);
            cw_printf(e->cw, CW_HELPERS, "    sc_task_env_%u *te = (sc_task_env_%u *)p;\n", tid, tid);
            if (op_ty->kind == TY_FN) {
                if (rdecl)
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn) { %s = te->fn(); memcpy(te->box->result, &sc_r, sizeof(sc_r)); }\n",
                              rdecl);
                else
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn) { (void)te->fn(); }\n");
            } else {
                const Type *ft = op_ty->elem ? ty_prune(op_ty->elem) : NULL;
                const Type *crt = (ft && ft->elem) ? ty_prune(ft->elem) : rt;
                if (rdecl && crt && !em_is_void(crt))
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn.fn) { %s = te->fn.fn(te->fn.env); memcpy(te->box->result, &sc_r, sizeof(sc_r)); }\n",
                              rdecl);
                else
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn.fn) { (void)te->fn.fn(te->fn.env); }\n");
                if (op_ty->kind == TY_OWN)
                    cw_printf(e->cw, CW_HELPERS, "    if (te->fn.drop) te->fn.drop(te->fn.env);\n");
            }
            cw_printf(e->cw, CW_HELPERS, "    te->box->done = 1;\n");
            cw_printf(e->cw, CW_HELPERS, "    free(te);\n}\n");

            sumry_note_cap(e, CAP_THREAD);
            sumry_note_call(e, "sc_task_start");
            em_printf(e, "sc_task_box_t *sc_tb_%u = (sc_task_box_t *)calloc(1, sizeof(sc_task_box_t));", tid);
            if (rname && !em_is_void(rt))
                em_printf(e, "if (sc_tb_%u) { sc_tb_%u->result = calloc(1, sizeof(%s)); }", tid, tid, rname);
            em_printf(e, "sc_task_env_%u *sc_te_%u = (sc_task_env_%u *)malloc(sizeof(sc_task_env_%u));",
                      tid, tid, tid, tid);
            em_printf(e, "if (sc_te_%u) { sc_te_%u->fn = (%s); sc_te_%u->box = sc_tb_%u; }",
                      tid, tid, op, tid, tid);
            snprintf(fn_buf, sizeof fn_buf, "sc_task_thunk_%u", tid);
            snprintf(env_buf, sizeof env_buf, "(void *)sc_te_%u", tid);
            em_printf(e, "if (sc_tb_%u && sc_te_%u) { (void)sc_task_start((sc_scope_t *)(uintptr_t)(%s), &sc_tb_%u->task, %s, %s); }",
                      tid, tid, tok ? tok : "0", tid, fn_buf, env_buf);
            if (dst && dst[0])
                em_printf(e, "(%s).node = sc_tb_%u;", dst, tid);
            return;
        }
        em_printf(e, "(void)(%s);", op ? op : "0");
    }
    if (dst && dst[0])
        em_printf(e, "(%s).node = (void *)0;", dst);
}

static void emit_task_join(Emit *e, const SirCall *c, const char *dst) {
    const SirPlace *dp;
    const Type *dt, *rt;
    const char *node;
    uint32_t id = e ? e->ntmp++ : 0;

    if (!e || !e->cw || !c)
        return;
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_task_join");
    node = c->u.call.nargs > 0
               ? task_node_expr(e, &c->u.call.args[0], NULL)
               : "0";
    dp = lv_term_call_dest(c);
    dt = emitx_place_present(dp) ? emitx_place_type(e, dp) : NULL;
    rt = result_ok_type(e, dt);
    cw_include(e->cw, "string.h", true);
    cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "{");
    em_printf(e, "    sc_task_box_t *sc_tjb_%u = (sc_task_box_t *)(%s);", id, node);
    em_printf(e, "    int sc_tjs_%u = sc_tjb_%u ? sc_task_join(&sc_tjb_%u->task) : SC_CANCELLED;", id, id, id);
    if (dst && dst[0]) {
        em_printf(e, "    memset(&(%s), 0, sizeof(%s));", dst, dst);
        em_printf(e, "    if (sc_tjs_%u == SC_CANCELLED) { (%s).tag = 1; }", id, dst);
        em_printf(e, "    else { (%s).tag = 0;", dst);
        if (rt && !em_is_void(rt))
            em_printf(e, "        if (sc_tjb_%u && sc_tjb_%u->result) { memcpy(&((%s).payload.Ok), sc_tjb_%u->result, sizeof((%s).payload.Ok)); }",
                      id, id, dst, id, dst);
        em_printf(e, "    }");
    }
    em_printf(e, "    if (sc_tjb_%u) { if (sc_tjb_%u->result) free(sc_tjb_%u->result); free(sc_tjb_%u); }",
              id, id, id, id);
    em_printf(e, "}");
}

static void emit_task_cancel(Emit *e, const SirCall *c, const char *dst) {
    const char *node;
    uint32_t id = e ? e->ntmp++ : 0;

    (void)dst;
    if (!e || !e->cw || !c)
        return;
    node = c->u.call.nargs > 0
               ? task_node_expr(e, &c->u.call.args[0], NULL)
               : "0";
    sumry_note_cap(e, CAP_THREAD);
    sumry_note_call(e, "sc_task_cancel");
    em_printf(e, "{ sc_task_box_t *sc_tcb_%u = (sc_task_box_t *)(%s); if (sc_tcb_%u) sc_task_cancel(&sc_tcb_%u->task); }",
              id, node, id, id);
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
    if (dst && dst[0] && dt && em_is_int(dt)) {
        em_printf(e, "(%s) = sc_checkpoint();", dst);
    } else if (dst && dst[0] && dt && !em_is_void(dt)) {
        uint32_t id = e->ntmp++;
        cw_include(e->cw, "string.h", true);
        em_printf(e, "{ int sc_chk_%u = sc_checkpoint(); memset(&(%s), 0, sizeof(%s)); (%s).tag = (uint8_t)(sc_chk_%u == SC_CANCELLED ? 1u : 0u); }",
                  id, dst, dst, dst, id);
    } else {
        em_printf(e, "(void)sc_checkpoint();");
    }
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
    if (dst && dst[0] && dt && em_is_int(dt)) {
        em_printf(e, "(%s) = sc_sleep_ms((uint64_t)(%s));", dst, ms);
    } else if (dst && dst[0] && dt && !em_is_void(dt)) {
        uint32_t id = e->ntmp++;
        cw_include(e->cw, "string.h", true);
        em_printf(e, "{ int sc_slp_%u = sc_sleep_ms((uint64_t)(%s)); memset(&(%s), 0, sizeof(%s)); (%s).tag = (uint8_t)(sc_slp_%u == SC_CANCELLED ? 1u : 0u); }",
                  id, ms, dst, dst, dst, id);
    } else {
        em_printf(e, "(void)sc_sleep_ms((uint64_t)(%s));", ms);
    }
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
