#include "sema/tc.h"

#include "base/codes.h"

/* M3b B43 (minimal): typeof(e) resolves the operand's type with effects
   suppressed.  The full Q199 rules (the no-effect check, E323-E325 and the
   in-place replacement of the node) are owned by B43; this entry point lets
   ty_elab resolve the operand and cache the type. */

const Type *tc_resolve_typeof(Tc *tc, HirTy *ht, TypeofCx cx) {
    const Type *t;
    bool ne0;

    (void)cx;
    if (!tc || !ht)
        return NULL;
    if (ht->ty)
        return ht->ty;
    if (!ht->expr)
        return tc_err(tc, ht->pos, E_399, "typeof without an operand");
    ne0 = tc->no_effect;
    tc->no_effect = true;
    t = check_expr(tc, ht->expr, NULL);
    tc->no_effect = ne0;
    if (!t)
        return tc_err(tc, ht->pos, E_399, "typeof operand has no type");
    ht->ty = t;
    return t;
}
