#include "meta_str.h"
#include "meta_tok.h"

#include "ct_int.h"

#include "ct.h"
#include "sema/sema.h"

static int hook_eval_const(Sema *s, HirDef *def, const CtVal **out) {
    return ct_eval_const(s, def, out);
}

static int hook_eval_len(Sema *s, const HirExpr *e, uint64_t *out) {
    return ct_eval_u64(s, e, out);
}

/* M2d installs the constant and length hooks; eval_when and expand are added
 * by the expansion pass (d13/d14). */
void ct_install(Sema *s) {
    SemaHooks h;

    if (!s)
        return;
    h = (SemaHooks){ 0 };
    h.eval_const = hook_eval_const;
    h.eval_len = hook_eval_len;
    sema_set_hooks(s, &h);
    ct_register_builtins();
    ct_register_target();
    ct_register_meta_str();
    ct_register_meta_tok();
}
