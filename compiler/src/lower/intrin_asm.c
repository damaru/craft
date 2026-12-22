#include "lower/emit_int.h"
#include "lower/intrin.h"

#include <string.h>

/* lower i28: inline assembly intrinsic emitter (IN_ASM). */
void intrin_asm_emit(Emit *e, const SirCall *c, const char *dst) {
    (void)dst;
    if (!e || !e->cw || !c)
        return;
    if (c->u.call.nargs > 0) {
        const char *tpl = emitx_operand(e, &c->u.call.args[0]);
        if (tpl && tpl[0]) {
            em_printf(e, "__asm__ volatile(%s);", tpl);
            return;
        }
    }
    em_printf(e, "__asm__ volatile(\"\");");
}
