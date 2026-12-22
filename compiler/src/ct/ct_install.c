#include "embed.h"
#include "meta_pos.h"
#include "meta_str.h"
#include "meta_tok.h"
#include "meta_types.h"
#include "meta_assert.h"
#include "meta_cat.h"
#include "meta_parse.h"
#include "meta_eval.h"
#include "meta_typeof.h"
#include "meta_try.h"
#include "meta_types.h"

#include "ct_int.h"

#include "ct.h"
#include "sema/sema.h"
#include "expand_call.h"

static int hook_eval_const(Sema *s, HirDef *def, const CtVal **out) {
    return ct_eval_const(s, def, out);
}

static int hook_eval_len(Sema *s, const HirExpr *e, uint64_t *out) {
    return ct_eval_u64(s, e, out);
}

static int hook_expand(Sema *s, Expansion *x) {
    return ct_expand_call(s, x);
}

/* sema installs the constant and length hooks; e20 adds expansion (the
 * expression-position call site drives it). */
void ct_install(Sema *s) {
    SemaHooks h;

    if (!s)
        return;
    h = (SemaHooks){ 0 };
    h.eval_const = hook_eval_const;
    h.eval_len = hook_eval_len;
    h.expand = hook_expand;
    sema_set_hooks(s, &h);
    ct_register_builtins();
    ct_register_target();
    ct_register_meta_str();
    ct_register_meta_tok();
    ct_register_embed();
    ct_register_meta_pos();
    ct_register_meta_types();
    ct_register_meta_assert();
    ct_register_meta_cat();
    ct_register_meta_parse();
    ct_register_meta_eval();
    ct_register_meta_typeof();
    ct_register_meta_try();
    ct_register_meta_types();
}
