#include "conc.h"

#include <inttypes.h>
#include <string.h>

#include "ct/ct.h"
#include "lower/emit_int.h"
#include "lower/lower.h"

/* Constant constructors of the concurrency library (spec/concurrency.md §5.6,
   spec/lib/atomic.md §6): `Atomic.new(c)` with a compile-time `c` lowers to a
   C99 static initializer through the thread binding's SC_ATOMICn_INIT(v),
   rather than running a constructor before main. */

static const HirExpr *unwrap_coerce(const HirExpr *e) {
    while (e && lv_expr_kind(e) == HK_COERCE) {
        const HirExpr *inner = lv_expr_co_operand(e);

        if (!inner)
            break;
        e = inner;
    }
    return e;
}

bool conc_const_init(Emit *e, const HirExpr *init, const Type *ty) {
    const HirExpr *call = unwrap_coerce(init);
    const HirExpr *const *args;
    uint32_t nargs = 0;
    unsigned bits = 0;
    uint64_t val = 0;
    Sema *sema;

    if (!e || !e->cw || !call || !ty)
        return false;
    if (!ctype_atomic_bits(e->cw, ty, &bits) || bits == 0)
        return false;
    if (!ct_is_atomic_new_init(call))
        return false;
    args = lv_expr_list(call, &nargs);
    if (nargs != 1 || !args || !args[0])
        return false;
    sema = emitx_sema(e);
    if (!sema || ct_eval_const_scalar(sema, args[0], &val) != 0)
        return false;
    cw_include(e->cw, "craft_thread.h", false);
    cw_printf(e->cw, CW_DATA, "{ SC_ATOMIC%u_INIT(%" PRIu64 "ULL) }", bits, val);
    return true;
}

void conc_register_const(void) {
    lower_register_const_init(conc_const_init);
}
