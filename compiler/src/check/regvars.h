#ifndef SC_CHECK_REGVARS_H
#define SC_CHECK_REGVARS_H

/* Region-variable allocation helpers (M5c c18; spec/borrow-checker.md
 * §10.6; compiler/docs/sir.md "Region inference" design item 1).
 *
 * `regions_alloc` (region.h) allocates the initial variable set of a body:
 * variable 0 is `static`, 1..nuniv are the universal lifetime parameters of
 * the body signature (`univ.c`), the next `local_nslots[l]` variables are
 * the slot occurrences of local l (one per slot; see
 * `regions_slot_var`), and the trailing variables are one scope-region
 * variable per `IN_SCOPE_ENTER` call in block order.
 *
 * Constraint passes may need fresh region variables after allocation (call
 * instantiations, loan regions).  `regions_new_vars` appends N zeroed
 * variables to `RegionCx.val` and returns the first new id (SIR_NONE on
 * failure); it grows the arena-owned value array in exponentially sized
 * chunks. */

#include "base.h"
#include "check/check.h"
#include "check/region.h"

/* Append N fresh region variables to RCX.  Returns the first new RVar id, or
 * SIR_NONE when the body arena is missing or the variable count would
 * overflow.  `RCX->val` must either be NULL with nvars 0 or hold nvars Bits
 * allocated in the body arena (regions_alloc establishes that). */
RVar regions_new_vars(RegionCx *rcx, uint32_t n);

/* Region variable of slot SLOT (0-based canonical slot index in the type of
 * LOCAL).  `SRK_STATIC` maps to static (0), `SRK_PARAM` to the universal
 * variable of its lifetime parameter (1 + id when in range), and
 * `SRK_ELIDED` to the local's slot variable `local_var0[local] + SLOT`.  The
 * slot occurrence variables allocated for named/static slots are also
 * seeded with the canonical value (see regions_alloc) so indexing
 * `local_var0[local] + SLOT` is a valid alias before solving.  Returns
 * SIR_NONE when LOCAL/SLOT is out of range. */
RVar regions_slot_var(const RegionCx *rcx, SirLocal local, uint32_t slot);

/* Region variable allocated for the IN_SCOPE_ENTER call that terminates
 * block BLK, or SIR_NONE when BLK has no such call. */
RVar regions_scope_var(const RegionCx *rcx, SirBlock blk);

/* Number of IN_SCOPE_ENTER calls (and therefore scope-region variables) in
 * the body. */
uint32_t regions_scope_count(const RegionCx *rcx);

#endif /* SC_CHECK_REGVARS_H */
