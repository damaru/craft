#include "sema/dynobj.h"

/* generics C04: the bounds of a trait object type (`R + Send + Sync + a`,
   generics.md §5, Q135, Q154; Requirement 24).

   `bound_reqs` are the requirements written after the principal requirement
   in the source (Send, Sync; the principal requirement R is not in the list);
   `rg` is the lifetime bound written as `+ a` (NULL when none). The answer
   sets the type checker's DB_SEND / DB_SYNC bits (types.h: TY_DYN's aux bits above the
   DynKind; dynobj.h defines no bit of its own) and carries `rg` in `outlives`.

   Variance is not stored here: a `dyn_own(R + a)` is covariant in `a` and may
   not outlive `a` (borrow-checker.md §10.6); the borrow checker's region solver reads the
   `DynOutlives` obligation dyn_coerce records for each coercion. The bits of
   `dyn_parse_bounds` are only the thread bounds written in the type: nothing
   is inferred from the payload, because the payload is erased. */

static bool is_prelude(GenCtx *g, ReqId r, PreludeReq k) {
    ReqId want;
    PreludeReq pk;

    if (!g || !r)
        return false;
    if (req_prelude_of(g, r) == k)
        return true;
    want = req_known(g, k);
    if (want && want == r)
        return true;
    /* A Send/Sync requirement collected before it was bound to its prelude
       name still matches by declaration. */
    pk = req_prelude_of(g, r);
    return pk == k;
}

DynBounds dyn_parse_bounds(GenCtx *g, const ReqId *bound_reqs, uint32_t n, const Region *rg) {
    DynBounds b;
    uint32_t i;

    b.bits = 0;
    b.outlives = rg;
    for (i = 0; i < n; i++) {
        ReqId r = bound_reqs ? bound_reqs[i] : 0;

        if (is_prelude(g, r, PR_SEND))
            b.bits |= DB_SEND;
        else if (is_prelude(g, r, PR_SYNC))
            b.bits |= DB_SYNC;
    }
    return b;
}
