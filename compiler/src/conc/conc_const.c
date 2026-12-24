#include "conc.h"

#include <inttypes.h>
#include <string.h>

#include "ct/ct.h"
#include "lower/consts.h"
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

static const char *sync_type_name(const Type *ty) {
    const HirDef *decl;

    if (!ty || ty->kind != TY_ADT)
        return NULL;
    decl = (const HirDef *)lv_ty_adt_decl(ty);
    if (!decl || !decl->name)
        return NULL;
    return intern_str_any(decl->name);
}

static bool emit_sync_const_init(Emit *e, const HirExpr *call, const Type *ty) {
    const char *nm = sync_type_name(ty);
    const HirExpr *const *args;
    uint32_t nargs = 0;

    if (!nm || !call || lv_expr_kind(call) != HX_CALL)
        return false;
    args = lv_expr_list(call, &nargs);
    if (strcmp(nm, "Condvar") == 0) {
        if (nargs != 0)
            return false;
        cw_include(e->cw, "craft_thread.h", false);
        cw_printf(e->cw, CW_DATA, "{ .cond_buf = SC_COND_INIT }");
        return true;
    }
    if (strcmp(nm, "Mutex") != 0 && strcmp(nm, "RwLock") != 0)
        return false;
    if (nargs != 1 || !args || !args[0])
        return false;
    {
        const Type *const *targs;
        uint32_t nt = 0;
        const CtVal *pv = NULL;
        const char *pinit;
        Sema *sema = emitx_sema(e);

        targs = lv_ty_args(ty, &nt);
        if (!sema || nt < 1 || !targs || !targs[0])
            return false;
        if (ct_eval_const_value(sema, args[0], &pv) != 0 || !pv)
            return false;
        pinit = const_cval_init(e->cw, pv, targs[0]);
        if (!pinit)
            return false;
        cw_include(e->cw, "craft_thread.h", false);
        cw_printf(e->cw, CW_DATA,
                  "{ .lock_buf = %s, .value = { .tag = 1, .payload = { .Some = %s } } }",
                  strcmp(nm, "Mutex") == 0 ? "SC_MUTEX_INIT" : "SC_RWLOCK_INIT",
                  pinit);
        return true;
    }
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
    if (ctype_atomic_bits(e->cw, ty, &bits) && bits != 0) {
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
    if (ct_is_conc_const_ctor_init(call))
        return emit_sync_const_init(e, call, ty);
    return false;
}

void conc_register_const(void) {
    lower_register_const_init(conc_const_init);
}
