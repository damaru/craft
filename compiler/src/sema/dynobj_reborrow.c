#include "sema/dynobj.h"

/* generics C07: the type of a reborrow of a trait object place
   (generics.md §5, Q135, Q154; Requirement 24).

   `&d` on a dyn_ref, dyn_mut(a, R) or dyn_own(R) place yields dyn_ref(b, R);
   `^d` on a dyn_mut(a, R) place or a var dyn_own(R) place yields dyn_mut(b, R),
   with b bounded by a. The Send/Sync bits of the object type are kept: the
   erased payload still implements them.

   `^d` on a dyn_ref place is not a type result (E003 at the caller), so
   `dyn_reborrow_type(g, dyn_ref, true, b)` returns NULL; the caller reports
   E003. A NULL `b` elides the region. NULL is also returned for a type that
   is not a trait object. */

const Type *dyn_reborrow_type(GenCtx *g, const Type *dyn_ty, bool exclusive, const Region *b) {
    DynKind k, nk;
    uint8_t bounds;

    if (!g || !g->tc || !dyn_ty || dyn_ty->kind != TY_DYN)
        return NULL;
    k = (DynKind)(dyn_ty->aux & 3);
    bounds = (uint8_t)(dyn_ty->aux >> 2);
    if (exclusive) {
        if (k == DYN_REF)
            return NULL;               /* E003 at the caller */
        nk = DYN_MUT;                  /* dyn_mut and dyn_own both reborrow as mut */
    } else {
        nk = DYN_REF;
    }
    return ty_dyn(g->tc, nk, dyn_ty->decl, dyn_ty->kids, dyn_ty->n,
                  b ? b : region_elided(g->tc), bounds);
}
