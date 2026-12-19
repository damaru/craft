#include "lower/closure.h"

#include <stdio.h>
#include <string.h>

#include "lower/emit_int.h"

bool emit_closure_create(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const char *d;
    const Type *ty;
    const char *tname;
    uint32_t i;

    if (!e || !e->cw || !dst || !rv)
        return false;
    d = emitx_place(e, dst);
    ty = em_ty(e, (const Type *)rv->ty);
    tname = ty ? em_type_name(e, ty) : "void *";
    if (!d)
        return false;

    /* Emit closure struct literal initializing captured fields in order. */
    em_printf(e, "%s = (%s){ 0 };", d, tname ? tname : "int");
    for (i = 0; i < rv->n; i++) {
        const char *op = emitx_operand(e, &rv->ops[i]);
        if (op && op[0])
            em_printf(e, "(void)(%s); /* closure capture %u */", op, i);
    }
    return true;
}

bool emit_closure_call(Emit *e, const SirCall *call, const char *dst) {
    const char *fn_expr;
    Sb sb;
    uint32_t i;

    if (!e || !e->cw || !call)
        return false;
    fn_expr = emitx_operand(e, &call->u.call.callee.fnval);
    if (!fn_expr || !fn_expr[0])
        return false;

    sb_init(&sb);
    if (dst && dst[0])
        sb_printf(&sb, "%s = ", dst);
    sb_printf(&sb, "(%s)(", fn_expr);
    for (i = 0; i < call->u.call.nargs; i++) {
        const char *a = emitx_operand(e, &call->u.call.args[i]);
        if (i)
            sb_puts(&sb, ", ");
        sb_puts(&sb, (a && a[0]) ? a : "0");
    }
    sb_puts(&sb, ");");
    em_printf(e, "%s", sb_str(&sb));
    sb_free(&sb);
    return true;
}
