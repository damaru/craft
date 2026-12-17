#ifndef SC_CHECK_SIGCACHE_H
#define SC_CHECK_SIGCACHE_H

/* Call-site signature instantiation (M5c c14; spec/borrow-checker.md §10.6
 * implicit lifetime arguments, Q76; compiler/docs/sir.md "Region inference"
 * design items 4 and 17).
 *
 * `sig_of` (declared in sig.h) caches `sig_elide` per HIR declaration id in
 * `CheckCx.sigs`.  `sig_instantiate` turns one cached signature plus the
 * callee's concrete type arguments into a region instance: fresh variables
 * for every lifetime parameter of the signature and for the region slots of
 * every type argument, the callee's parameter/result slots mapped to those
 * variables (`SG_TPARAM` expands to the type argument's slots), and the
 * declared/implied bounds mapped to the fresh lifetime variables for the
 * constraint pass.
 *
 * Fresh variables are contiguous (`var0 .. var0 + nvars - 1`) and are added
 * to `RegionCx` with `regions_new_vars`; every call receives a distinct
 * block.  The returned record is owned by the caller's arena and is intended
 * to be stored in `RegionCx.calls` for diagnostics. */

#include "base.h"
#include "check/check.h"
#include "check/region.h"
#include "check/sig.h"

struct CallInst {
    HirId decl; const SirSig *sig;                      /* callee declaration and cached signature */
    const SirTy *targs; uint32_t ntargs;                /* caller's concrete type arguments */
    RVar var0; uint32_t nvars;                          /* fresh variable block [var0, var0+nvars) */
    uint32_t nlife; RVar *life;                         /* [nlife] fresh variable per lifetime parameter */
    uint32_t ntarg;                                     /* number of type-argument slot tables */
    uint32_t *targ_slot0, *targ_nslots; RVar *targ_var; /* slots of each type argument, fresh */
    uint32_t nparam;
    uint32_t *param_slot0, *param_nslots; RVar *param_var;  /* expanded parameter slots */
    uint32_t nparam_slots;
    uint32_t nret_slots; RVar *ret_var;                 /* expanded result slots */
    uint32_t nbound; RVar *bound_longer, *bound_shorter;    /* declared obligations */
    uint32_t nimplied; RVar *implied_longer, *implied_shorter; /* implied parameter WFs */
};
typedef struct CallInst CallInst;

/* Instantiate CAL's signature for one call inside RCX.  CAL->sig is used when
 * set; otherwise the signature is looked up by CAL->decl (and finally elided
 * from CAL->def when both are present).  On success *OUT is filled, RCX's
 * variable table has been extended by OUT->nvars and true is returned.
 * Returns false when RCX or OUT is NULL, no signature is available, or the
 * variable table cannot grow. */
bool sig_instantiate(CheckCx *cx, RegionCx *rcx, const SirCallee *cal,
                     struct CallInst *out);

#endif /* SC_CHECK_SIGCACHE_H */
