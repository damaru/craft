#include "lower/emit_int.h"
#include "lower/mono.h"

#include <stdio.h>

#include "base/codes.h"
#include "lower/cconst.h"

/* c26: SIR terminators other than calls (c27): goto, branch/switch with
   typed case values (the discriminants of Q200), return, trap and the
   diverging path. */

static void term_line(Emit *e, const SirTerm *t) {
    if (e && e->cw && t)
        cw_line(e->cw, CW_FUNCS, lv_origin_pos(lv_term_origin(t)));
}

bool emit_term_goto(Emit *e, const SirTerm *t) {
    const char *lbl;

    if (!e || !e->cw || !t)
        return false;
    term_line(e, t);
    lbl = emitx_block(e, lv_term_goto_target(t));
    cw_printf(e->cw, CW_FUNCS, "goto %s;\n", lbl ? lbl : "sc_bb0");
    return true;
}

bool emit_term_switch(Emit *e, const SirTerm *t) {
    const SirOperand *discr;
    const Type *dt = NULL;
    const char *de;
    uint32_t i, n;
    SirBlock otherwise;
    Pos pos;

    if (!e || !e->cw || !t)
        return false;
    term_line(e, t);
    discr = lv_term_switch_discr(t);
    dt = lv_operand_ty(discr);
    if (!dt && discr && lv_operand_kind(discr) != SO_CONST)
        dt = emitx_place_type(e, lv_operand_place(discr));
    de = emitx_operand(e, discr);
    n = lv_term_switch_ncase(t);
    otherwise = lv_term_switch_otherwise(t);
    pos = lv_origin_pos(lv_term_origin(t));
    if (dt && lv_ty_kind(dt) == TY_PRIM && lv_ty_prim(dt) == P_BOOL)
        cw_printf(e->cw, CW_FUNCS, "switch ((int)(%s)) {\n", de ? de : "0");
    else
        cw_printf(e->cw, CW_FUNCS, "switch (%s) {\n", de ? de : "0");
    for (i = 0; i < n; i++) {
        const SirCase *c = lv_term_switch_case(t, i);
        const char *lit;
        const char *lbl;

        if (!c)
            continue;
        lit = emitx_lit_i64(e, lv_case_value(c), dt);
        lbl = emitx_block(e, lv_case_target(c));
        cw_printf(e->cw, CW_FUNCS, "case %s: goto %s;\n",
                  lit ? lit : "0", lbl ? lbl : "sc_bb0");
    }
    if (otherwise != SIR_NONE) {
        const char *lbl = emitx_block(e, otherwise);

        cw_printf(e->cw, CW_FUNCS, "default: goto %s;\n", lbl ? lbl : "sc_bb0");
    } else {
        cw_printf(e->cw, CW_FUNCS, "default: ");
        emitx_trap_unreachable(e, pos);
    }
    cw_printf(e->cw, CW_FUNCS, "}\n");
    return true;
}

bool emit_term_return(Emit *e, const SirTerm *t) {
    const Type *rt = NULL;

    if (!e || !e->cw || !t)
        return false;
    term_line(e, t);
    if (e->body) {
        rt = lv_body_ret_ty(e->body);
        if (!rt && e->fn)
            rt = lv_fn_result(e->fn);
    } else if (e->fn) {
        rt = lv_fn_result(e->fn);
    }
    if (!rt || (rt->kind == TY_PRIM && rt->prim == P_VOID) ||
        (e->mono && mono_ty(e->mono, rt)->kind == TY_PRIM &&
         mono_ty(e->mono, rt)->prim == P_VOID)) {
        if (emit_fn_is_main(e, e->fn))
            cw_printf(e->cw, CW_FUNCS, "return 0;\n");
        else
            cw_printf(e->cw, CW_FUNCS, "return;\n");
    } else {
        cw_printf(e->cw, CW_FUNCS, "return %s;\n", emitx_local(e, 0));
    }
    return true;
}

bool emit_term_trap(Emit *e, const SirTerm *t) {
    uint8_t k;
    Pos pos;

    if (!e || !e->cw || !t)
        return false;
    term_line(e, t);
    k = lv_term_trap_kind(t);
    pos = lv_origin_pos(lv_term_origin(t));
    if (k == 0) {
        emitx_trap_unreachable(e, pos);
    } else {
        emitx_trap_explicit(e, pos, lv_term_trap_msg(t));
    }
    return true;
}

bool emit_sir_term(Emit *e, const SirTerm *t) {
    if (!e || !t)
        return false;
    switch (lv_term_kind(t)) {
    case TM_GOTO:
        return emit_term_goto(e, t);
    case TM_SWITCH:
        return emit_term_switch(e, t);
    case TM_CALL:
        return emit_term_call(e, t);
    case TM_RETURN:
        return emit_term_return(e, t);
    case TM_TRAP:
        return emit_term_trap(e, t);
    default:
        if (e->cw)
            cw_printf(e->cw, CW_FUNCS,
                      "/* E600-slice: SIR terminator kind %u */\n",
                      (unsigned)lv_term_kind(t));
        return false;
    }
}
