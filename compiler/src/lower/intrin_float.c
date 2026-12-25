/* Primitive float method intrinsic emitters (prelude/floats.craft). */

#include "lower/emit_int.h"
#include "lower/intrin.h"
#include "lower/mono.h"
#include "sema/types.h"

#include <string.h>

static bool float_receiver_is_f32(Emit *e, const SirTerm *t, const HirDef *def) {
    if (lv_term_call_nargs(t) > 0) {
        const SirOperand *a0 = lv_term_call_arg(t, 0);
        const Type *ty = a0 ? lv_operand_ty(a0) : NULL;

        if (ty && e->mono)
            ty = mono_ty(e->mono, ty);
        if (ty && ty->kind == TY_PRIM && ty->prim == P_F32)
            return true;
        if (ty && ty->kind == TY_PRIM && ty->prim == P_F64)
            return false;
    }
    if (def && def->as.fn.ret && def->as.fn.ret->ty) {
        const Type *rt = ty_prune(def->as.fn.ret->ty);

        if (rt && rt->kind == TY_PRIM && rt->prim == P_F32)
            return true;
    }
    return false;
}

bool intrin_float_method_emit(Emit *e, const SirTerm *t, const HirDef *def) {
    const char *mname;
    const SirPlace *dst;
    const char *dname = NULL;
    const char *a0 = NULL, *a1 = NULL, *a2 = NULL;
    const char *fn = NULL;
    bool f32;
    uint32_t nargs;

    if (!e || !e->cw || !t || !def)
        return false;
    mname = def->name ? intern_str_any(def->name) : NULL;
    if (!mname)
        return false;
    dst = lv_term_call_dest(t);
    if (dst && emitx_place_present(dst))
        dname = emitx_place(e, dst);
    nargs = lv_term_call_nargs(t);
    if (nargs > 0)
        a0 = emitx_operand(e, lv_term_call_arg(t, 0));
    if (nargs > 1)
        a1 = emitx_operand(e, lv_term_call_arg(t, 1));
    if (nargs > 2)
        a2 = emitx_operand(e, lv_term_call_arg(t, 2));
    if (!dname) {
        if (lv_term_call_target(t) != SIR_NONE)
            cw_printf(e->cw, CW_FUNCS, "goto %s;\n", emitx_block(e, lv_term_call_target(t)));
        return true;
    }
    f32 = float_receiver_is_f32(e, t, def);
    if (strcmp(mname, "abs") == 0)
        fn = f32 ? "sc_math_fabsf" : "sc_math_fabs";
    else if (strcmp(mname, "min") == 0)
        fn = f32 ? "sc_math_fminf" : "sc_math_fmin";
    else if (strcmp(mname, "max") == 0)
        fn = f32 ? "sc_math_fmaxf" : "sc_math_fmax";
    else if (strcmp(mname, "sqrt") == 0)
        fn = f32 ? "sc_math_sqrtf" : "sc_math_sqrt";
    else if (strcmp(mname, "exp") == 0)
        fn = f32 ? "sc_math_expf" : "sc_math_exp";
    else if (strcmp(mname, "ln") == 0)
        fn = f32 ? "sc_math_logf" : "sc_math_log";
    else if (strcmp(mname, "clamp") != 0)
        return false;
    cw_include(e->cw, "craft_math.h", true);
    if (strcmp(mname, "clamp") == 0) {
        const char *lo = f32 ? "sc_math_fmaxf" : "sc_math_fmax";
        const char *hi = f32 ? "sc_math_fminf" : "sc_math_fmin";
        const char *ty = f32 ? "float" : "double";

        cw_printf(e->cw, CW_FUNCS,
                  "{ %s _x = (%s); %s _lo = (%s); %s _hi = (%s); "
                  "%s = %s(%s(_x, _lo), _hi); }\n",
                  ty, a0 ? a0 : "0", ty, a1 ? a1 : "0", ty, a2 ? a2 : "0",
                  dname, hi, lo);
        sumry_note_call(e, hi);
    } else if (nargs > 1) {
        cw_printf(e->cw, CW_FUNCS, "%s = %s((%s), (%s));\n",
                  dname, fn, a0 ? a0 : "0", a1 ? a1 : "0");
        sumry_note_call(e, fn);
    } else {
        cw_printf(e->cw, CW_FUNCS, "%s = %s((%s));\n",
                  dname, fn, a0 ? a0 : "0");
        sumry_note_call(e, fn);
    }
    return true;
}

void intrin_float_method_wrap(Emit *e, const SirCall *c, const char *dst) {
    (void)dst;
    (void)intrin_float_method_emit(e, (const SirTerm *)c, lv_callee_def(lv_call_callee(c)));
}
