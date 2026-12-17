#ifndef SC_CHECK_UNIV_H
#define SC_CHECK_UNIV_H

/* Universal regions of a body (M5c c16; spec/borrow-checker.md §10.6;
 * compiler/docs/sir.md "Region inference").
 *
 * Variable 0 is `static` and contains every point of the body and every
 * universal end marker.  Variables 1 .. nuniv are the named lifetime
 * parameters of the body (`SirBody.sig->nlife`; declared lifetime
 * parameters and the fresh elided ones, in signature order).  Element
 * `npoints + i` is the end marker `end(i)` of lifetime index `i` (variable
 * `i + 1`).
 *
 * `univ_init` seeds `val[0]` with every element and each universal variable
 * with every body point, its own end marker and the end markers of every
 * lifetime it outlives through the transitive closure of the declared
 * (`sig->bound`) and implied (`sig->implied`) bounds. */

#include "base.h"
#include "intern.h"
#include "check/region.h"
#include "check/sig.h"

/* Number of universal lifetime variables of SIG (0 when SIG is NULL). */
uint32_t univ_count(const struct SirSig *sig);

/* Fill the universal region values of RCX.  RCX->body, RCX->val, RCX->nvars,
 * RCX->nuniv and RCX->nelem must already be allocated; `val[u]` is zeroed for
 * every u.  Does not allocate region variables. */
void univ_init(RegionCx *rcx);

/* Element index of the end marker of universal variable U, or SIR_NONE if U
 * is not a universal lifetime variable (1..nuniv). */
uint32_t univ_end_elem(const RegionCx *rcx, RVar u);

/* Universal variable whose end marker is ELEM, or SIR_NONE if ELEM is a
 * point element or out of range. */
RVar univ_end_var(const RegionCx *rcx, uint32_t elem);

/* Universal variable for lifetime-parameter index IDX (0-based in
 * body->sig), or SIR_NONE if out of range. */
RVar univ_life_var(const RegionCx *rcx, uint32_t idx);

/* Universal variable for the named lifetime NAME, or SIR_NONE if the body
 * signature does not declare it. */
RVar univ_name_var(const RegionCx *rcx, Sym name);

/* True when LONGER outlives SHORTER in the declared/implied bound closure of
 * the body signature, including reflexivity and `static` outliving every
 * lifetime. */
bool univ_declared_outlives(const RegionCx *rcx, RVar longer, RVar shorter);

/* True when ELEM is justified by the declared bound closure on universal
 * region U: every point is contained in every universal, and an end marker
 * end(V) is justified exactly when U outlives V in the closure. */
bool univ_justified(const RegionCx *rcx, RVar u, uint32_t elem);

#endif /* SC_CHECK_UNIV_H */
