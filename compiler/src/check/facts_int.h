#ifndef SC_CHECK_FACTS_INT_H
#define SC_CHECK_FACTS_INT_H

/* Private shared state of the borrowck body facts (`facts.c` events/CSR,
 * `facts_state.c` block-entry ownership and loan replay,
 * spec/borrow-checker.md §10.12 phase 6). `facts.h` is the public proof
 * interface; nothing outside the facts implementation includes this header. */

#include "base.h"
#include "facts.h"
#include "region.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "own.h"

struct BodyFacts {
    const SirBody *body;
    uint32_t npoints;
    uint32_t nblocks;
    uint32_t nlocals;
    uint32_t nloans;
    FactEvent *ev;             /* sorted by pt, then recorded order */
    uint32_t *ev_first;        /* CSR offsets, npoints + 1 entries */
    uint32_t nev;
    OwnState *state_entry;     /* nblocks * nlocals */
    Bits **loan_entry;         /* per block: in-scope loans at block entry */
    Bits **loop_roots;         /* per block: loop-invalidation roots or NULL */
    const RegionCx *regions;   /* arena copy of the solved region table, or NULL */
    RVar *loan_var;            /* per loan: its slot-0 region variable, or SIR_NONE */
};

/* Attach the block-entry ownership table, the block-entry in-scope loan
 * bitsets, the optional solved-region filter and the loop-invalidation root
 * sets to F. All allocations come from AR (the body arena). */
void facts_state_attach(struct BodyFacts *f, Arena *ar, const OwnInfo *own,
                        const LoanFlow *lf);

#endif /* SC_CHECK_FACTS_INT_H */
