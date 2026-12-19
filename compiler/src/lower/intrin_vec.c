#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "lower/mono.h"

#include <stdio.h>
#include <string.h>

#include "ct/value.h"
#include "sema/tcfg.h"

/* M6c2 i31: SIMD vector/mask method & unchecked load/store emitters (Q202).
   Method IDs match sir/build_call.c vec_method_names[]:
     0:splat, 1:select, 2:load, 3:store, 4:load_unchecked, 5:store_unchecked,
     6:shuffle, 7:to_array, 8:reduce_add, 9:reduce_add_ordered, 10:fma,
     11:abs, 12:min, 13:max, 14:all, 15:any */

enum {
    VM_SPLAT = 0,
    VM_SELECT = 1,
    VM_LOAD = 2,
    VM_STORE = 3,
    VM_LOAD_UNCHECKED = 4,
    VM_STORE_UNCHECKED = 5,
    VM_SHUFFLE = 6,
    VM_TO_ARRAY = 7,
    VM_REDUCE_ADD = 8,
    VM_REDUCE_ADD_ORDERED = 9,
    VM_FMA = 10,
    VM_ABS = 11,
    VM_MIN = 12,
    VM_MAX = 13,
    VM_ALL = 14,
    VM_ANY = 15
};

static const Type *mono_t(Emit *e, const Type *t) {
    if (e && e->mono && t)
        t = mono_ty(e->mono, t);
    return ty_prune(t);
}

static uint32_t lanes_of(const Type *t) {
    if (!t || !t->len || t->len->k != CONST_VAL)
        return 0;
    return (uint32_t)t->len->val;
}

static bool is_vec_ext(const Emit *e) {
    return e && e->cfg && e->cfg->simd == SIMD_VECTOR_SIZE;
}

static void emit_lane_lval(Emit *e, const char *expr, bool is_mask,
                           bool vec_mode, const char *idx) {
    if (is_mask || !vec_mode)
        em_printf(e, "((%s).lane[%s])", expr, idx);
    else
        em_printf(e, "((%s)[%s])", expr, idx);
}

void intrin_vec_method_emit(Emit *e, const SirCall *c, const char *dst) {
    int mid = -1;
    const Type *rty = NULL;
    uint32_t n;
    bool vec_mode;
    char iv[32];

    if (!e || !e->cw || !c || c->u.call.nargs < 2)
        return;
    if (c->u.call.args[0].kind == SO_CONST && c->u.call.args[0].k &&
        c->u.call.args[0].k->k == CV_INT)
        mid = (int)c->u.call.args[0].k->as.i;
    rty = mono_t(e, lv_operand_ty(&c->u.call.args[1]));
    if (!rty)
        rty = mono_t(e, lv_operand_ty(&c->u.call.args[0]));
    n = lanes_of(rty);
    vec_mode = is_vec_ext(e);
    snprintf(iv, sizeof iv, "sc_vi%u", (unsigned)e->ntemp++);

    switch (mid) {
    case VM_SPLAT: {
        const char *recv, *val;

        if (!dst || !dst[0] || c->u.call.nargs < 3 || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        val = emitx_operand(e, &c->u.call.args[2]);
        em_printf(e, "(void)(%s); for (size_t %s = 0; %s < %u; %s++) { ",
                  recv ? recv : "0", iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, false, vec_mode, iv);
        em_printf(e, " = (%s); }\n", val ? val : "0");
        return;
    }
    case VM_SELECT: {
        const char *recv, *a0, *a1;
        const char *mexpr, *texpr, *fexpr;
        const Type *res_ty;
        bool res_mask;

        if (!dst || !dst[0] || c->u.call.nargs < 4 || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        a0 = emitx_operand(e, &c->u.call.args[2]);
        a1 = emitx_operand(e, &c->u.call.args[3]);
        if (rty && rty->kind == TY_MASK) {
            mexpr = recv;
            texpr = a0;
            fexpr = a1;
            res_ty = mono_t(e, lv_operand_ty(&c->u.call.args[2]));
        } else {
            mexpr = a0;
            texpr = recv;
            fexpr = a1;
            res_ty = rty;
        }
        res_mask = res_ty && res_ty->kind == TY_MASK;
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                  iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, res_mask, vec_mode, iv);
        em_printf(e, " = ((%s).lane[%s]) ? ", mexpr ? mexpr : "0", iv);
        emit_lane_lval(e, texpr ? texpr : "0", res_mask, vec_mode, iv);
        em_printf(e, " : ");
        emit_lane_lval(e, fexpr ? fexpr : "0", res_mask, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_LOAD: {
        const char *sl, *ix;

        if (!dst || !dst[0] || c->u.call.nargs < 4 || n == 0)
            return;
        sl = emitx_operand(e, &c->u.call.args[2]);
        ix = emitx_operand(e, &c->u.call.args[3]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                  iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, false, vec_mode, iv);
        em_printf(e, " = (%s).ptr[(size_t)(%s) + %s]; }\n",
                  sl ? sl : "0", ix ? ix : "0", iv);
        return;
    }
    case VM_STORE: {
        const char *sl, *ix, *val;

        if (c->u.call.nargs < 5 || n == 0)
            return;
        sl = emitx_operand(e, &c->u.call.args[2]);
        ix = emitx_operand(e, &c->u.call.args[3]);
        val = emitx_operand(e, &c->u.call.args[4]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { "
                     "(%s).ptr[(size_t)(%s) + %s] = ",
                  iv, iv, (unsigned)n, iv, sl ? sl : "0", ix ? ix : "0", iv);
        emit_lane_lval(e, val ? val : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_TO_ARRAY: {
        const char *recv;

        if (!dst || !dst[0] || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { (%s).a[%s] = ",
                  iv, iv, (unsigned)n, iv, dst, iv);
        emit_lane_lval(e, recv ? recv : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_REDUCE_ADD:
    case VM_REDUCE_ADD_ORDERED: {
        const char *recv;

        if (!dst || !dst[0] || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "(%s) = 0; for (size_t %s = 0; %s < %u; %s++) { (%s) += ",
                  dst, iv, iv, (unsigned)n, iv, dst);
        emit_lane_lval(e, recv ? recv : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_FMA: {
        const char *a, *b, *d;

        if (!dst || !dst[0] || c->u.call.nargs < 4 || n == 0)
            return;
        a = emitx_operand(e, &c->u.call.args[1]);
        b = emitx_operand(e, &c->u.call.args[2]);
        d = emitx_operand(e, &c->u.call.args[3]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                  iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, false, vec_mode, iv);
        em_printf(e, " = (");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, " * ");
        emit_lane_lval(e, b ? b : "0", false, vec_mode, iv);
        em_printf(e, ") + ");
        emit_lane_lval(e, d ? d : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_ABS: {
        const char *a;

        if (!dst || !dst[0] || n == 0)
            return;
        a = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                  iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, false, vec_mode, iv);
        em_printf(e, " = (");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, " < 0) ? -");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, " : ");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_MIN:
    case VM_MAX: {
        const char *a, *b;
        const char *op = (mid == VM_MIN) ? "<" : ">";

        if (!dst || !dst[0] || c->u.call.nargs < 3 || n == 0)
            return;
        a = emitx_operand(e, &c->u.call.args[1]);
        b = emitx_operand(e, &c->u.call.args[2]);
        em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                  iv, iv, (unsigned)n, iv);
        emit_lane_lval(e, dst, false, vec_mode, iv);
        em_printf(e, " = (");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, " %s ", op);
        emit_lane_lval(e, b ? b : "0", false, vec_mode, iv);
        em_printf(e, ") ? ");
        emit_lane_lval(e, a ? a : "0", false, vec_mode, iv);
        em_printf(e, " : ");
        emit_lane_lval(e, b ? b : "0", false, vec_mode, iv);
        em_printf(e, "; }\n");
        return;
    }
    case VM_ALL: {
        const char *m;

        if (!dst || !dst[0] || n == 0)
            return;
        m = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "(%s) = true; for (size_t %s = 0; %s < %u; %s++) { "
                     "if (!((%s).lane[%s])) { (%s) = false; break; } }\n",
                  dst, iv, iv, (unsigned)n, iv, m ? m : "0", iv, dst);
        return;
    }
    case VM_ANY: {
        const char *m;

        if (!dst || !dst[0] || n == 0)
            return;
        m = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "(%s) = false; for (size_t %s = 0; %s < %u; %s++) { "
                     "if ((%s).lane[%s]) { (%s) = true; break; } }\n",
                  dst, iv, iv, (unsigned)n, iv, m ? m : "0", iv, dst);
        return;
    }
    default: {
        const char *recv = emitx_operand(e, &c->u.call.args[1]);

        em_printf(e, "(void)(%s); /* vec_method %d */\n",
                  recv ? recv : "0", mid);
        return;
    }
    }
}

void intrin_vec_load_unchecked_emit(Emit *e, const SirCall *c, const char *dst) {
    const Type *rty;
    uint32_t n;
    bool vec_mode;
    const char *sl, *ix;
    char iv[32];

    if (!e || !e->cw || !c || !dst || !dst[0] || c->u.call.nargs < 3)
        return;
    rty = mono_t(e, lv_operand_ty(&c->u.call.args[0]));
    n = lanes_of(rty);
    if (n == 0)
        return;
    vec_mode = is_vec_ext(e);
    sl = emitx_operand(e, &c->u.call.args[1]);
    ix = emitx_operand(e, &c->u.call.args[2]);
    snprintf(iv, sizeof iv, "sc_vl%u", (unsigned)e->ntemp++);
    em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
              iv, iv, (unsigned)n, iv);
    emit_lane_lval(e, dst, false, vec_mode, iv);
    em_printf(e, " = (%s).ptr[(size_t)(%s) + %s]; }\n",
              sl ? sl : "0", ix ? ix : "0", iv);
}

void intrin_vec_store_unchecked_emit(Emit *e, const SirCall *c, const char *dst) {
    const Type *rty;
    uint32_t n;
    bool vec_mode;
    const char *sl, *ix, *val;
    char iv[32];

    (void)dst;
    if (!e || !e->cw || !c || c->u.call.nargs < 4)
        return;
    rty = mono_t(e, lv_operand_ty(&c->u.call.args[0]));
    n = lanes_of(rty);
    if (n == 0)
        return;
    vec_mode = is_vec_ext(e);
    sl = emitx_operand(e, &c->u.call.args[1]);
    ix = emitx_operand(e, &c->u.call.args[2]);
    val = emitx_operand(e, &c->u.call.args[3]);
    snprintf(iv, sizeof iv, "sc_vs%u", (unsigned)e->ntemp++);
    em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { "
                 "(%s).ptr[(size_t)(%s) + %s] = ",
              iv, iv, (unsigned)n, iv, sl ? sl : "0", ix ? ix : "0", iv);
    emit_lane_lval(e, val ? val : "0", false, vec_mode, iv);
    em_printf(e, "; }\n");
}
