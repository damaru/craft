#include "dyn.h"

#include <stdio.h>
#include <string.h>

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "sir/intrin.h"

/* M10c: C99 emitters for pragma(dynamic) list[...] / map{...} literals
 * (IN_DYN_LIST, IN_DYN_MAP -> libsc_dyn.a calls against craft_dyn.h).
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
    } else if (dst && dst[0] && dt && em_is_int(dt)) {
        em_printf(e, "    (%s) = (int64_t)(uintptr_t)sc_dlp_%u;", dst, id);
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
    } else if (dst && dst[0] && dt && em_is_int(dt)) {
        em_printf(e, "    (%s) = (int64_t)(uintptr_t)sc_dmp_%u;", dst, id);
    } else if (dst && dst[0]) {
        em_printf(e, "    (void)(%s);", dst);
    }
    em_printf(e, "}");
}

static void dyn_box_decl(Emit *e, const SirOperand *arg, const char *vname,
                         uint32_t id, uint32_t idx) {
    const Type *ty = arg_type(e, arg);
    const char *ex = emitx_operand(e, arg);

    if (!ex || !ex[0])
        ex = "0";
    if (ty && is_dyn_type(e, ty)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "    sc_dyn %s;", vname);
        em_printf(e, "    memcpy(&%s, &(%s), sizeof(sc_dyn));", vname, ex);
    } else if (ty && em_is_bool(ty)) {
        em_printf(e, "    sc_dyn %s = sc_dyn_bool((int)(%s));", vname, ex);
    } else if (ty && em_is_int(ty)) {
        em_printf(e, "    sc_dyn %s = sc_dyn_from_int((int64_t)(%s));", vname, ex);
    } else if (ty && em_is_float(ty)) {
        em_printf(e, "    sc_dyn %s = sc_dyn_from_float((double)(%s));", vname, ex);
    } else if (ty && ty_prune(ty)->kind == TY_STR) {
        em_printf(e, "    sc_str sc_bs_%u_%u = (%s);", id, idx, ex);
        em_printf(e, "    sc_dyn %s = sc_dyn_str_static((const char *)sc_bs_%u_%u.ptr, sc_bs_%u_%u.len);",
                  vname, id, idx, id, idx);
    } else {
        em_printf(e, "    (void)(%s);", ex);
        em_printf(e, "    sc_dyn %s = sc_dyn_null();", vname);
    }
}

static void dyn_store_dyn(Emit *e, const char *dst, const char *src) {
    if (!dst || !dst[0])
        return;
    cw_include(e->cw, "string.h", true);
    em_printf(e, "    memcpy(&(%s), &(%s), sizeof(sc_dyn));", dst, src);
}

static const Type *dyn_call_dest_type(Emit *e, const SirCall *c) {
    const SirPlace *dp = lv_call_dest(c);

    if (!dp || !emitx_place_present(dp))
        return NULL;
    return em_ty(e, emitx_place_type(e, dp));
}

static void dyn_emit_bin_add(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_add(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_bin_sub(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_sub(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_bin_mul(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_mul(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_bin_div(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_div(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_bin_rem(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_rem(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

/* The generic bool helper above needs the actual formatted expression; the
   wrappers below print it directly. */
static void dyn_emit_eq(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_deep_eq(%s, %s) != 0);", dst, v0, v1);
    em_printf(e, "}");
}
static void dyn_emit_ne(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_deep_eq(%s, %s) == 0);", dst, v0, v1);
    em_printf(e, "}");
}
static void dyn_emit_lt(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_lt(%s, %s) != 0);", dst, v0, v1);
    em_printf(e, "}");
}
static void dyn_emit_le(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_le(%s, %s) != 0);", dst, v0, v1);
    em_printf(e, "}");
}
static void dyn_emit_gt(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_lt(%s, %s) != 0);", dst, v1, v0);
    em_printf(e, "}");
}
static void dyn_emit_ge(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_le(%s, %s) != 0);", dst, v1, v0);
    em_printf(e, "}");
}
static void dyn_emit_land(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_truthy(%s) && sc_dyn_truthy(%s));", dst, v0, v1);
    em_printf(e, "}");
}
static void dyn_emit_lor(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_truthy(%s) || sc_dyn_truthy(%s));", dst, v0, v1);
    em_printf(e, "}");
}

static void dyn_emit_neg(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    em_printf(e, "    sc_dyn %s = sc_dyn_neg(%s);", vr, v0);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}
static void dyn_emit_not(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_truthy(%s) == 0);", dst, v0);
    em_printf(e, "}");
}
static void dyn_emit_truthy(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    if (dst) em_printf(e, "    (%s) = (sc_dyn_truthy(%s) != 0);", dst, v0);
    em_printf(e, "}");
}

static void dyn_emit_index_get(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    em_printf(e, "    sc_dyn %s = sc_dyn_index_get(%s, %s);", vr, v0, v1);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_index_set(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32], v1[32], v2[32];
    (void)dst;
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(v1, sizeof v1, "sc_dv_%u_1", id);
    snprintf(v2, sizeof v2, "sc_dv_%u_2", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_box_decl(e, lv_call_arg(c, 1), v1, id, 1);
    dyn_box_decl(e, lv_call_arg(c, 2), v2, id, 2);
    em_printf(e, "    sc_dyn_index_set(%s, %s, %s);", v0, v1, v2);
    em_printf(e, "}");
}

static void dyn_emit_call(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    uint32_t nargs = lv_call_nargs(c);
    uint32_t i, n = nargs > 0 ? nargs - 1 : 0;
    char v0[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    if (n > 0) {
        em_printf(e, "    sc_dyn sc_da_%u[%u];", id, n);
        for (i = 0; i < n; i++) {
            char vi[32];
            snprintf(vi, sizeof vi, "sc_dv_%u_%u", id, i + 1);
            dyn_box_decl(e, lv_call_arg(c, i + 1), vi, id, i + 1);
            em_printf(e, "    sc_da_%u[%u] = %s;", id, i, vi);
        }
        em_printf(e, "    sc_dyn %s = sc_dyn_call(%s, sc_da_%u, %u);", vr, v0, id, n);
    } else {
        em_printf(e, "    sc_dyn %s = sc_dyn_call(%s, (const sc_dyn *)0, 0);", vr, v0);
    }
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_method(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    uint32_t nargs = lv_call_nargs(c);
    uint32_t i, n = nargs > 2 ? nargs - 2 : 0;
    const SirOperand *namearg = lv_call_arg(c, 1);
    const char *nameex = namearg ? emitx_operand(e, namearg) : NULL;
    char v0[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    em_printf(e, "    sc_str sc_nm_%u = (%s);", id, (nameex && nameex[0]) ? nameex : "((sc_str){0,0})");
    if (n > 0) {
        em_printf(e, "    sc_dyn sc_da_%u[%u];", id, n);
        for (i = 0; i < n; i++) {
            char vi[32];
            snprintf(vi, sizeof vi, "sc_dv_%u_%u", id, i + 1);
            dyn_box_decl(e, lv_call_arg(c, i + 2), vi, id, i + 1);
            em_printf(e, "    sc_da_%u[%u] = %s;", id, i, vi);
        }
        em_printf(e, "    sc_dyn %s = sc_dyn_invoke(%s, (const char *)sc_nm_%u.ptr, sc_nm_%u.len, sc_da_%u, %u);",
                  vr, v0, id, id, id, n);
    } else {
        em_printf(e, "    sc_dyn %s = sc_dyn_invoke(%s, (const char *)sc_nm_%u.ptr, sc_nm_%u.len, (const sc_dyn *)0, 0);",
                  vr, v0, id, id);
    }
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_prop(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    const SirOperand *namearg = lv_call_arg(c, 1);
    const char *nameex = namearg ? emitx_operand(e, namearg) : NULL;
    char v0[32], vr[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    snprintf(vr, sizeof vr, "sc_dr_%u", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    em_printf(e, "    sc_str sc_nm_%u = (%s);", id, (nameex && nameex[0]) ? nameex : "((sc_str){0,0})");
    em_printf(e, "    sc_dyn %s = sc_dyn_get_prop(%s, (const char *)sc_nm_%u.ptr, sc_nm_%u.len);",
              vr, v0, id, id);
    dyn_store_dyn(e, dst, vr);
    em_printf(e, "}");
}

static void dyn_emit_box(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    char v0[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    dyn_store_dyn(e, dst, v0);
    em_printf(e, "}");
}

static void dyn_emit_unbox(Emit *e, const SirCall *c, const char *dst) {
    uint32_t id = e->ntmp++;
    const Type *rt = dyn_call_dest_type(e, c);
    char v0[32];
    snprintf(v0, sizeof v0, "sc_dv_%u_0", id);
    em_printf(e, "{");
    dyn_box_decl(e, lv_call_arg(c, 0), v0, id, 0);
    rt = rt ? ty_prune(rt) : NULL;
    if (rt && dst) {
        if (rt->kind == TY_PRIM && ty_is_prim(rt, P_BOOL)) {
            em_printf(e, "    (%s) = (sc_dyn_as_bool(%s) != 0);", dst, v0);
        } else if (rt && ty_is_int(rt)) {
            const char *ct = em_type_name(e, rt);
            em_printf(e, "    (%s) = (%s)(sc_dyn_as_int(%s));", dst, ct ? ct : "int64_t", v0);
        } else if (rt && ty_is_float(rt)) {
            const char *ct = em_type_name(e, rt);
            em_printf(e, "    (%s) = (%s)(sc_dyn_as_float(%s));", dst, ct ? ct : "double", v0);
        } else if (rt && rt->kind == TY_STR) {
            const char *ct = em_type_name(e, rt);
            em_printf(e, "    { size_t sc_un_%u = 0; const uint8_t *sc_up_%u = sc_dyn_as_str(%s, &sc_un_%u); (%s) = ((%s){ (const uint8_t *)sc_up_%u, sc_un_%u }); }",
                      id, id, v0, id, dst, ct ? ct : "sc_str", id, id);
        }
    }
    em_printf(e, "}");
}

void dyn_register_emit(void) {
    intrin_register_emit(IN_DYN_LIST, emit_dyn_list);
    intrin_register_emit(IN_DYN_MAP,  emit_dyn_map);
    intrin_register_emit(IN_DYN_ADD,  dyn_emit_bin_add);
    intrin_register_emit(IN_DYN_SUB,  dyn_emit_bin_sub);
    intrin_register_emit(IN_DYN_MUL,  dyn_emit_bin_mul);
    intrin_register_emit(IN_DYN_DIV,  dyn_emit_bin_div);
    intrin_register_emit(IN_DYN_REM,  dyn_emit_bin_rem);
    intrin_register_emit(IN_DYN_EQ,   dyn_emit_eq);
    intrin_register_emit(IN_DYN_NE,   dyn_emit_ne);
    intrin_register_emit(IN_DYN_LT,   dyn_emit_lt);
    intrin_register_emit(IN_DYN_LE,   dyn_emit_le);
    intrin_register_emit(IN_DYN_GT,   dyn_emit_gt);
    intrin_register_emit(IN_DYN_GE,   dyn_emit_ge);
    intrin_register_emit(IN_DYN_LAND, dyn_emit_land);
    intrin_register_emit(IN_DYN_LOR,  dyn_emit_lor);
    intrin_register_emit(IN_DYN_NEG,  dyn_emit_neg);
    intrin_register_emit(IN_DYN_NOT,  dyn_emit_not);
    intrin_register_emit(IN_DYN_TRUTHY, dyn_emit_truthy);
    intrin_register_emit(IN_DYN_INDEX_GET, dyn_emit_index_get);
    intrin_register_emit(IN_DYN_INDEX_SET, dyn_emit_index_set);
    intrin_register_emit(IN_DYN_CALL, dyn_emit_call);
    intrin_register_emit(IN_DYN_METHOD, dyn_emit_method);
    intrin_register_emit(IN_DYN_PROP, dyn_emit_prop);
    intrin_register_emit(IN_DYN_BOX, dyn_emit_box);
    intrin_register_emit(IN_DYN_UNBOX, dyn_emit_unbox);
}
