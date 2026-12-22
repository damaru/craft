/* lower i13: trap, unreachable and sizeof/alignof intrinsic emitters. */

#include "lower/emit_int.h"

#include "sir/intrin.h"

static void trap_fail(Emit *e) {
    if (e)
        e->failed = true;
}

void intrin_trap_trap(Emit *e, const SirCall *c, const char *dst) {
    (void)dst;
    if (!e || !c) {
        trap_fail(e);
        return;
    }
    if (lv_call_nargs(c) > 0) {
        emitx_trap_explicit(e, lv_origin_pos(lv_term_origin(c)),
                            lv_call_arg(c, 0));
    } else {
        emitx_trap_unreachable(e, lv_origin_pos(lv_term_origin(c)));
    }
}

void intrin_trap_unreachable(Emit *e, const SirCall *c, const char *dst) {
    (void)dst;
    if (!e || !c) {
        trap_fail(e);
        return;
    }
    emitx_trap_unreachable(e, lv_origin_pos(lv_term_origin(c)));
}

void intrin_trap_sizeof(Emit *e, const SirCall *c, const char *dst) {
    const Type *t;
    const char *ct;

    if (!e || !e->cw || !c || !dst) {
        trap_fail(e);
        return;
    }
    t = lv_call_ntargs(c) > 0 ? ty_prune(lv_call_targ(c, 0)) : NULL;
    ct = t ? ctype_of(e->cw, t) : NULL;
    if (!ct) {
        trap_fail(e);
        return;
    }
    /* Compile-time sizeof forms are also handled in emit_operand.c; this
       thin emitter covers the run-time intrinsic spelling. */
    em_printf(e, "%s = (size_t)sizeof(%s);", dst, ct);
}

void intrin_trap_alignof(Emit *e, const SirCall *c, const char *dst) {
    const Type *t;
    const char *ct;

    if (!e || !e->cw || !c || !dst) {
        trap_fail(e);
        return;
    }
    t = lv_call_ntargs(c) > 0 ? ty_prune(lv_call_targ(c, 0)) : NULL;
    ct = t ? ctype_of(e->cw, t) : NULL;
    if (!ct) {
        trap_fail(e);
        return;
    }
    cw_include(e->cw, "craft_base.h", false);
    em_printf(e, "%s = (size_t)SC_ALIGNOF(%s);", dst, ct);
}
