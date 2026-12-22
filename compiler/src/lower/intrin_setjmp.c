#include "lower/emit_int.h"
#include "lower/intrin.h"

/* lower i30: setjmp / longjmp intrinsic emitters (Q148, E407).
 * Sets e->fn_volatile = true so locals of functions calling setjmp stay
 * volatile-qualified across non-local returns. */

void intrin_setjmp_emit(Emit *e, const SirCall *c, const char *dst) {
    const char *buf;

    if (!e || !e->cw || !c || c->u.call.nargs < 1)
        return;
    e->fn_volatile = true;
    if (cw_once(e->cw, "hdr:setjmp.h"))
        cw_printf(e->cw, CW_INCLUDES, "#include <setjmp.h>\n");
    buf = emitx_operand(e, &c->u.call.args[0]);
    if (dst && dst[0])
        em_printf(e, "%s = (int32_t)setjmp(*(jmp_buf *)(%s));", dst, buf ? buf : "0");
    else
        em_printf(e, "(void)setjmp(*(jmp_buf *)(%s));", buf ? buf : "0");
}

void intrin_longjmp_emit(Emit *e, const SirCall *c, const char *dst) {
    const char *buf;
    const char *val;

    (void)dst;
    if (!e || !e->cw || !c || c->u.call.nargs < 2)
        return;
    if (cw_once(e->cw, "hdr:setjmp.h"))
        cw_printf(e->cw, CW_INCLUDES, "#include <setjmp.h>\n");
    buf = emitx_operand(e, &c->u.call.args[0]);
    val = emitx_operand(e, &c->u.call.args[1]);
    em_printf(e, "longjmp(*(jmp_buf *)(%s), (int)(%s));", buf ? buf : "0", val ? val : "1");
}
