#ifndef SC_CHECK_SLOTS_H
#define SC_CHECK_SLOTS_H

/* Canonical region slots, declaration variance and the Drop-Check Rule slot
 * mask (borrowck; spec/borrow-checker.md §10.4, §10.6, Q192/Q207; Q205).
 *
 * `variance_compose` and `variance_join` are the variance lattice of
 * `variance.c`: SV_BIV < SV_CO, SV_CONTRA < SV_INV, with join(CO, CONTRA) =
 * INV. `variance_of_decl` writes the declared lifetime and type parameter
 * variances of DECL; `variance_of_adt` does the same for an ADT application,
 * taking the counts from the application (`adt->nrg`, `adt->n`).
 *
 * `ty_slots` enumerates the region occurrences of a type in canonical
 * depth-first order into `out` (up to `cap` entries) and returns the total
 * slot count. `drop_slots` returns the same total and fills `mask` with one
 * byte per slot, 1 when dropping a value of the type uses that slot's
 * lifetime (the Drop-Check Rule of §10.4). */

#include "base.h"
#include "sema/types.h"
#include "sir/tyview.h"

struct GenCtx;                          /* sema/generics.h */
struct Env;                             /* sema/generics.h */

SirVariance variance_compose(SirVariance outer, SirVariance inner);
SirVariance variance_join(SirVariance a, SirVariance b);
void variance_of_decl(TyCtx *tc, const void *decl, uint32_t nlife, uint32_t ntype,
                      SirVariance *life, SirVariance *type);
void variance_of_adt(TyCtx *tc, const Type *adt,
                     SirVariance *life, uint32_t nlife,
                     SirVariance *type, uint32_t ntype);
uint32_t ty_slots(TyCtx *tc, const Type *t, SirSlot *out, uint32_t cap);
uint32_t drop_slots(TyCtx *tc, struct GenCtx *g, const struct Env *env,
                    const Type *t, uint8_t *mask, uint32_t cap);

#endif /* SC_CHECK_SLOTS_H */
