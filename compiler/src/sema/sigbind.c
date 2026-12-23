#include "sema/tyops.h"

/* generics A09: rules.md B.5 for a generic bound function.

   `implement(T: type) PartialEq(Vec(T)) { const equals = vec_equals; }` binds
   `vec_equals(U: type, a: ref(Vec(U)), b: ref(Vec(U)))`: the bound function
   brings its own parameters, which are "instantiated with the implementation's
   parameters". So the bound function's parameters are the flexible side and
   everything the operation signature mentions - the protocol's parameters,
   already substituted by the implementation's arguments, and the operation's own
   parameters - is rigid. Lifetimes are ignored here: the elision and renaming
   half of Q154 is the borrow checker's (`unit_checks`), over the pairs check_sat records. */

bool sig_bind_generic(TyCtx *tc, const Type *op_sig, const Type *fn_sig, Decl fn_owner,
                      Subst *out) {
    Arena *ar = tyctx_arena(tc);
    Unifier *u = unif_new(ar);
    const Type *a[1], *b[1];

    if (!op_sig || !fn_sig)
        return false;
    a[0] = op_sig;
    b[0] = fn_sig;
    /* ob is NULL: only fn_owner's parameters are variables. */
    if (!unif_args(u, tc, fn_owner, NULL, a, b, 1))
        return false;
    return unif_bindings(u, tc, fn_owner, out);
}
