#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "lower/mono.h"

#include <stdio.h>
#include <string.h>

#include "ct/value.h"
#include "lower/chelp.h"
#include "sema/tcfg.h"

/* M6c2 i31: SIMD vector/mask method & unchecked load/store emitters (Q202).
   Method IDs match sir/build_call.c vec_method_names[]:
     0:splat, 1:select, 2:load, 3:store, 4:load_unchecked, 5:store_unchecked,
     6:shuffle, 7:to_array, 8:reduce_add, 9:reduce_add_ordered, 10:fma,
     11:abs, 12:min, 13:max, 14:all, 15:any.

   In vector_size mode a checked load/store emits one vec-range bounds check
   for the whole vector and moves the vector with memcpy (no pointer-alignment
   or aliasing assumption; the compiler turns the fixed-size copy into one
   vector load/store).  The portable mode keeps the element loop after the
   same one-per-vector check.  Float fma uses a target("fma") helper only when
   the target's feature list guarantees fma; otherwise the portable lane order
   (a * b then + c, no contraction) is kept.  reduce_add uses a balanced tree
   and reduce_add_ordered the left fold, so both lowerings agree. */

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

static bool target_has_feature(const Emit *e, const char *name) {
    uint32_t i;

    if (!e || !e->cfg || !name)
        return false;
    for (i = 0; i < e->cfg->nfeatures; i++)
        if (e->cfg->features && e->cfg->features[i] &&
            strcmp(e->cfg->features[i], name) == 0)
            return true;
    return false;
}

static bool lane_is_float(const Type *rty) {
    const Type *lane = rty ? ty_prune(rty->elem) : NULL;

    return lane && lane->kind == TY_PRIM &&
           (lane->prim == P_F32 || lane->prim == P_F64);
}

/* Emit the target("fma") vector helper once per vector type and return its
   name.  The target feature list is the promise that the instruction is
   available; GCC/Clang vectorize the lane loop to one or more native FMA
   instructions (or an exact scalar fmaf/fma call at -O0). */
static const char *vec_fma_helper(Emit *e, const Type *rty) {
    const Type *lane = ty_prune(rty ? rty->elem : NULL);
    const char *vtype = emitx_type(e, rty);
    const char *ct = emitx_type(e, lane);
    char *name;
    Cw *w;
    uint32_t n;

    if (!e || !e->cw || !vtype || !ct || !lane_is_float(rty))
        return NULL;
    n = lanes_of(rty);
    if (n == 0)
        return NULL;
    w = e->cw;
    name = em_fmt(e, "sc_fma_%s", vtype);
    if (!name)
        return NULL;
    if (cw_once(w, name)) {
        cw_include(w, "stddef.h", true);
        cw_printf(w, CW_HELPERS,
                  "static inline __attribute__((target(\"fma\"))) %s %s(%s a, %s b, %s c)\n"
                  "{\n"
                  "    %s r;\n"
                  "    size_t i;\n"
                  "    for (i = 0; i < %u; i++)\n"
                  "        r[i] = %s(a[i], b[i], c[i]);\n"
                  "    return r;\n"
                  "}\n\n",
                  vtype, name, vtype, vtype, vtype, vtype, (unsigned)n,
                  lane->prim == P_F32 ? "__builtin_fmaf" : "__builtin_fma");
    }
    return name;
}

/* The checked slice base: one range check covers lanes [i, i + n). */
static const char *vec_check_base(Emit *e, const SirCall *c, uint32_t lane_idx,
                                  uint32_t n, const char *prefix) {
    const SirOperand *ixop;
    const Type *ixty;
    IntKind ik;
    const char *ix, *sl, *fn, *file;
    char tmp[32];
    unsigned line = 1, col = 1;

    if (lv_call_nargs(c) <= lane_idx)
        return NULL;
    ixop = lv_call_arg(c, lane_idx);
    ixty = ixop ? ty_prune(lv_operand_ty(ixop)) : NULL;
    ik = em_int_kind(ixty);
    fn = chelp_vec_index(e->cw, ik);
    sl = emitx_operand(e, lv_call_arg(c, lane_idx - 1));
    ix = emitx_operand(e, ixop);
    if (!fn || !sl || !ix)
        return NULL;
    cw_include(e->cw, "stddef.h", true);
    snprintf(tmp, sizeof tmp, "%s%u", prefix, (unsigned)e->ntemp++);
    em_line_col(e, &line, &col);
    file = em_file(e);
    em_printf(e, "size_t %s = %s((%s), (size_t)((%s).len), (size_t)%u, %s, %u, %u);\n",
              tmp, fn, ix, sl, (unsigned)n, file ? file : "\"\"", line, col);
    return em_fmt(e, "%s", tmp);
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
        const char *sl, *base, *recv;

        if (!dst || !dst[0] || c->u.call.nargs < 4 || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        sl = emitx_operand(e, &c->u.call.args[2]);
        em_printf(e, "(void)(%s);\n", recv ? recv : "0");
        base = vec_check_base(e, c, 3, n, "sc_vb");
        if (!sl || !base)
            return;
        if (vec_mode) {
            cw_include(e->cw, "string.h", true);
            em_printf(e, "memcpy(&(%s), (%s).ptr + %s, sizeof(%s));\n",
                      dst, sl, base, dst);
        } else {
            em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
                      iv, iv, (unsigned)n, iv);
            emit_lane_lval(e, dst, false, vec_mode, iv);
            em_printf(e, " = (%s).ptr[%s + %s]; }\n", sl, base, iv);
        }
        return;
    }
    case VM_STORE: {
        const char *sl, *val, *base, *vtype, *recv;

        if (c->u.call.nargs < 5 || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        sl = emitx_operand(e, &c->u.call.args[2]);
        val = emitx_operand(e, &c->u.call.args[4]);
        em_printf(e, "(void)(%s);\n", recv ? recv : "0");
        base = vec_check_base(e, c, 3, n, "sc_vb");
        if (!sl || !val || !base)
            return;
        if (vec_mode) {
            vtype = emitx_type(e, rty);
            if (!vtype)
                return;
            cw_include(e->cw, "string.h", true);
            em_printf(e, "%s sc_sv%u = (%s);\n", vtype,
                      (unsigned)e->ntemp++, val);
            em_printf(e, "memcpy((%s).ptr + %s, &sc_sv%u, sizeof(sc_sv%u));\n",
                      sl, base, (unsigned)(e->ntemp - 1),
                      (unsigned)(e->ntemp - 1));
        } else {
            em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { "
                         "(%s).ptr[%s + %s] = ",
                      iv, iv, (unsigned)n, iv, sl, base, iv);
            emit_lane_lval(e, val, false, vec_mode, iv);
            em_printf(e, "; }\n");
        }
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
        const char *lt;

        if (!dst || !dst[0] || n == 0)
            return;
        recv = emitx_operand(e, &c->u.call.args[1]);
        lt = emitx_type(e, ty_prune(rty->elem));
        if (!recv || !lt)
            return;
        if (mid == VM_REDUCE_ADD_ORDERED) {
            em_printf(e, "(%s) = ", dst);
            emit_lane_lval(e, recv, false, vec_mode, "0");
            em_printf(e, "; for (size_t %s = 1; %s < %u; %s++) { (%s) += ",
                      iv, iv, (unsigned)n, iv, dst);
            emit_lane_lval(e, recv, false, vec_mode, iv);
            em_printf(e, "; }\n");
        } else if (n == 1) {
            em_printf(e, "(%s) = ", dst);
            emit_lane_lval(e, recv, false, vec_mode, "0");
            em_printf(e, ";\n");
        } else {
            char an[32];
            unsigned id = (unsigned)e->ntemp++;

            snprintf(an, sizeof an, "sc_ra%u", id);
            cw_include(e->cw, "stddef.h", true);
            em_printf(e, "{\n    %s %s[%u];\n"
                         "    for (size_t %s = 0; %s < %u; %s++) %s[%s] = ",
                      lt, an, (unsigned)n, iv, iv, (unsigned)n, iv, an, iv);
            emit_lane_lval(e, recv, false, vec_mode, iv);
            em_printf(e, ";\n    for (size_t sc_rs%u = 1; sc_rs%u < %u; sc_rs%u *= 2)\n"
                         "        for (size_t %s = 0; %s < %u; %s += 2 * sc_rs%u)\n"
                         "            %s[%s] = %s[%s] + %s[%s + sc_rs%u];\n"
                         "    (%s) = %s[0];\n}\n",
                      id, id, (unsigned)n, id,
                      iv, iv, (unsigned)n, iv, id,
                      an, iv, an, iv, an, iv, id, dst, an);
        }
        return;
    }
    case VM_FMA: {
        const char *a, *b, *d, *recv;

        if (!dst || !dst[0] || c->u.call.nargs < 5 || n == 0)
            return;
        /* The receiver only names the vector type; the three operands are
           the x, y and z of fma(x, y, z). */
        recv = emitx_operand(e, &c->u.call.args[1]);
        em_printf(e, "(void)(%s);\n", recv ? recv : "0");
        a = emitx_operand(e, &c->u.call.args[2]);
        b = emitx_operand(e, &c->u.call.args[3]);
        d = emitx_operand(e, &c->u.call.args[4]);
        if (vec_mode && lane_is_float(rty) && target_has_feature(e, "fma")) {
            const char *fn = vec_fma_helper(e, rty);

            if (fn) {
                em_printf(e, "(%s) = %s(%s, %s, %s);\n", dst, fn,
                          a ? a : "0", b ? b : "0", d ? d : "0");
                return;
            }
        }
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
    {
        const char *recv = emitx_operand(e, &c->u.call.args[0]);

        em_printf(e, "(void)(%s);\n", recv ? recv : "0");
    }
    sl = emitx_operand(e, &c->u.call.args[1]);
    ix = emitx_operand(e, &c->u.call.args[2]);
    if (!sl || !ix)
        return;
    if (vec_mode) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "memcpy(&(%s), (%s).ptr + (size_t)(%s), sizeof(%s));\n",
                  dst, sl, ix, dst);
        return;
    }
    snprintf(iv, sizeof iv, "sc_vl%u", (unsigned)e->ntemp++);
    em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { ",
              iv, iv, (unsigned)n, iv);
    emit_lane_lval(e, dst, false, vec_mode, iv);
    em_printf(e, " = (%s).ptr[(size_t)(%s) + %s]; }\n", sl, ix, iv);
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
    {
        const char *recv = emitx_operand(e, &c->u.call.args[0]);

        em_printf(e, "(void)(%s);\n", recv ? recv : "0");
    }
    sl = emitx_operand(e, &c->u.call.args[1]);
    ix = emitx_operand(e, &c->u.call.args[2]);
    val = emitx_operand(e, &c->u.call.args[3]);
    if (!sl || !ix || !val)
        return;
    if (vec_mode) {
        const char *vtype = emitx_type(e, rty);
        unsigned id = (unsigned)e->ntemp++;

        if (!vtype)
            return;
        cw_include(e->cw, "string.h", true);
        em_printf(e, "%s sc_su%u = (%s);\n", vtype, id, val);
        em_printf(e, "memcpy((%s).ptr + (size_t)(%s), &sc_su%u, sizeof(sc_su%u));\n",
                  sl, ix, id, id);
        return;
    }
    snprintf(iv, sizeof iv, "sc_vs%u", (unsigned)e->ntemp++);
    em_printf(e, "for (size_t %s = 0; %s < %u; %s++) { "
                 "(%s).ptr[(size_t)(%s) + %s] = ",
              iv, iv, (unsigned)n, iv, sl, ix, iv);
    emit_lane_lval(e, val, false, vec_mode, iv);
    em_printf(e, "; }\n");
}
