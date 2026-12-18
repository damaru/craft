#ifndef SC_CHECK_REGION_H
#define SC_CHECK_REGION_H

/* M5 region side tables (M5a a03; spec/borrow-checker.md §10.6, §10.12).
 * Regions do not appear in SIR; the checker keeps them here, indexed by the
 * final `SirPt` numbering (`sir_number` runs again in elaboration).
 *
 * Variable 0 is `static` (contains every point and every end marker);
 * variables 1..nuniv are the universal regions (the named lifetime
 * parameters of the body); the rest are local, one per slot occurrence of
 * each local (`regvars.c`, c18) plus one per `IN_SCOPE_ENTER` call.
 * `RegionCx.val[var]` is a bitset over `nelem` elements: the body's points
 * first, then the universal end markers (`univ.c`, c16).
 *
 * `Outlives` is `longer: shorter` (region(longer) contains region(shorter)),
 * with the point that produced the constraint and its flow reason
 * (`RegReason`: RS_ASSIGN, RS_CALL, RS_RETURN, RS_STORE, RS_CAPTURE,
 * RS_LIVE, RS_BOUND; the first cause per element is what
 * `region_explain` prints, location-insensitively).
 *
 * `RegionCx.calls` holds the instantiated callee signatures
 * (`struct CallInst`, owned by the constraint pass) for diagnostics.
 * `LoanFlow` is the per-block forward dataflow over loan bitsets
 * (`loanscope.c`, c21): loans in scope at block entry and the parallel
 * two-phase activation bitset.  `Live` is the liveness result of
 * `liveness.c` (c19). */

#include "base.h"
#include "diag.h"
#include "vec.h"
#include "sir/bits.h"
#include "sir/sir.h"

typedef struct CheckCx CheckCx;     /* check.h */
typedef struct Live Live;           /* liveness.c (c19): use-live/drop-live bitsets */
struct CallInst;                    /* instantiated callee signature, for diagnostics */

typedef uint32_t RVar;                                          /* 0 = static; 1..nuniv = universal; rest local */
typedef enum { RS_ASSIGN, RS_CALL, RS_RETURN, RS_STORE, RS_CAPTURE, RS_LIVE, RS_BOUND } RegReason;  /* Outlives.reason */
typedef struct { RVar longer, shorter; SirPt at; uint8_t reason; } Outlives;  /* RS_ASSIGN, RS_CALL, RS_RETURN, RS_STORE, RS_CAPTURE, RS_LIVE, RS_BOUND */
typedef struct RegionCx {
    SirBody *body; uint32_t nvars, nuniv, nelem;                /* elements: points then end markers */
    VEC(Outlives) cons; Bits *val;                              /* val[var] */
    uint32_t *local_var0; uint32_t *local_nslots;               /* per SirLocal */
    VEC(struct CallInst) calls;                                 /* instantiated signatures, for diagnostics */
} RegionCx;
typedef struct LoanFlow { Bits *in_scope_entry; Bits *active_entry; const RegionCx *regions; } LoanFlow;   /* per block; regions: solved region table attached by loanflow_compute (M5e e21) */
void  regions_alloc(RegionCx*, CheckCx*);        /* regvars.c, univ.c */
void  regions_liveness(RegionCx*, const Live*);  /* liveregions.c */
int   regions_solve(RegionCx*);                  /* regsolve.c */
void  loanflow_compute(const RegionCx*, LoanFlow*);   /* loanscope.c */
bool  loan_in_scope(const RegionCx*, const LoanFlow*, SirLoan, SirPt);  /* scans from block entry to the point */
void  region_explain(const RegionCx*, RVar, uint32_t elem, DiagId, Diags*);   /* regdiag.c, location-insensitive notes */

#endif
