#include "dyn.h"

#include <stdio.h>
#include <string.h>

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "sir/intrin.h"

/* M10c: C99 emitters for pragma(dynamic) list[...] / map{...} literals
 * (IN_DYN_LIST, IN_DYN_MAP -> libsc_dyn.a calls against safec_dyn.h).
 *
 * libsc_dyn.a allocates through sc_gc_alloc, so both emitters record CAP_GC
 * in the unit summary so the linker pulls in libsc_gc_boehm.a (-lgc). */

static const Type *arg_type(Emit *e, const SirOperand *arg) {
    const Type *t = lv_operand_ty(arg);

    if (!t && lv_operand_place(arg))
        t = emitx_place_type(e, lv_operand_place(arg));
    return em_ty(e, t);
}

static bool is_dyn_type(Emit *e, const Type *t) {
    const TyCtx *tc = e && e->cw ? cw_tyctx(e->cw) : NULL;
    const char *nm;

    t = t ? ty_prune(t) : NULL;
    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    nm = tc ? tyctx_sym_str(tc, lv_def_name((const HirDef *)t->decl)) : NULL;
    return nm && strcmp(nm, "Dyn") == 0;
}

static void emit_arg_as_dyn(Emit *e, const SirOperand *arg, uint32_t id,
                            uint32_t idx) {
    const Type *ty = arg_type(e, arg);
    const char *ex = emitx_operand(e, arg);

    if (!ex || !ex[0])
        ex = "0";
    if (ty && em_is_bool(ty)) {
        em_printf(e, "sc_dyn sc_dv_%u_%u = sc_dyn_bool((int)(%s));", id, idx, ex);
    } else if (ty && em_is_int(ty)) {
        em_printf(e, "sc_dyn sc_dv_%u_%u = sc_dyn_from_int((int64_t)(%s));", id, idx, ex);
    } else if (ty && em_is_float(ty)) {
        em_printf(e, "sc_dyn sc_dv_%u_%u = sc_dyn_from_float((double)(%s));", id, idx, ex);
    } else if (ty && ty->kind == TY_STR) {
        em_printf(e, "sc_str sc_ds_%u_%u = %s;", id, idx, ex);
        em_printf(e, "sc_dyn sc_dv_%u_%u = sc_dyn_str_static((const char *)sc_ds_%u_%u.ptr, sc_ds_%u_%u.len);",
                  id, idx, id, idx, id, idx);
    } else if (is_dyn_type(e, ty)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "sc_dyn sc_dv_%u_%u;", id, idx);
        em_printf(e, "memcpy(&sc_dv_%u_%u, &(%s), sizeof(sc_dyn));", id, idx, ex);
    } else {
        em_printf(e, "(void)(%s);", ex);
        em_printf(e, "sc_dyn sc_dv_%u_%u = sc_dyn_null();", id, idx);
    }
}

static void emit_dyn_list(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id, i;
    const SirPlace *dp;
    const Type *dt;

    if (!e || !e->cw || !c)
        return;
    id = e->ntmp++;
    sumry_note_cap(e, CAP_GC);
    sumry_note_call(e, "sc_dyn_list_new");
    em_printf(e, "{");
    em_printf(e, "    sc_dyn sc_dl_%u = sc_dyn_list_new();", id);
    em_printf(e, "    sc_dyn_list_t *sc_dlp_%u = sc_dyn_as_list(sc_dl_%u);", id, id);
    for (i = 0; i < c->u.call.nargs; i++) {
        emit_arg_as_dyn(e, &c->u.call.args[i], id, i);
        em_printf(e, "    sc_dyn_list_push(sc_dlp_%u, sc_dv_%u_%u);", id, id, i);
    }
    dp = lv_term_call_dest(c);
    dt = emitx_place_present(dp) ? em_ty(e, emitx_place_type(e, dp)) : NULL;
    if (dst && dst[0] && dt && is_dyn_type(e, dt)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "    memcpy(&(%s), &sc_dl_%u, sizeof(sc_dyn));", dst, id);
    } else if (dst && dst[0]) {
        em_printf(e, "    (void)(%s);", dst);
    }
    em_printf(e, "}");
}

static void emit_dyn_map(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id, i;
    const SirPlace *dp;
    const Type *dt;

    if (!e || !e->cw || !c)
        return;
    id = e->ntmp++;
    sumry_note_cap(e, CAP_GC);
    sumry_note_call(e, "sc_dyn_map_new");
    em_printf(e, "{");
    em_printf(e, "    sc_dyn sc_dm_%u = sc_dyn_map_new();", id);
    em_printf(e, "    sc_dyn_map_t *sc_dmp_%u = sc_dyn_as_map(sc_dm_%u);", id, id);
    for (i = 0; i + 1 < c->u.call.nargs; i += 2) {
        const SirOperand *karg = &c->u.call.args[i];
        const SirOperand *varg = &c->u.call.args[i + 1];
        const Type *kty = arg_type(e, karg);

        emit_arg_as_dyn(e, varg, id, i + 1);
        if (kty && kty->kind == TY_STR) {
            const char *kex = emitx_operand(e, karg);
            em_printf(e, "    sc_str sc_mk_%u_%u = %s;", id, i, (kex && kex[0]) ? kex : "((sc_str){0,0})");
            em_printf(e, "    sc_dyn_map_set_str(sc_dmp_%u, (const char *)sc_mk_%u_%u.ptr, sc_mk_%u_%u.len, sc_dv_%u_%u);",
                      id, id, i, id, i, id, i + 1);
        } else {
            emit_arg_as_dyn(e, karg, id, i);
            em_printf(e, "    sc_dyn_map_set(sc_dmp_%u, sc_dv_%u_%u, sc_dv_%u_%u);",
                      id, id, i, id, i + 1);
        }
    }
    dp = lv_term_call_dest(c);
    dt = emitx_place_present(dp) ? em_ty(e, emitx_place_type(e, dp)) : NULL;
    if (dst && dst[0] && dt && is_dyn_type(e, dt)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "    memcpy(&(%s), &sc_dm_%u, sizeof(sc_dyn));", dst, id);
    } else if (dst && dst[0]) {
        em_printf(e, "    (void)(%s);", dst);
    }
    em_printf(e, "}");
}

void dyn_register_emit(void) {
    intrin_register_emit(IN_DYN_LIST, emit_dyn_list);
    intrin_register_emit(IN_DYN_MAP,  emit_dyn_map);
}
