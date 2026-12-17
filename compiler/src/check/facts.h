#ifndef SC_CHECK_FACTS_H
#define SC_CHECK_FACTS_H

/* M5 body facts: the M7 event interface (M5a a03; spec/borrow-checker.md
 * §10.12, C.3a).  `facts_build` (d19) scans the final SIR after the loan
 * flow exists; `facts_state.c` (e21) attaches `State[P]` and the live loan
 * set `L[P]`.  Events are keyed by `SirPt`, sorted, with a CSR index.
 *
 * A two-phase loan's `FEV_MUT_LOAN` event is at its activation point (the
 * call terminator); `FEV_RAW_EXPOSE` comes from a borrow-to-raw cast;
 * `FEV_ASSIGN` carries the root of the assigned place; `FEV_UNSAFE_ENTER`/
 * `FEV_UNSAFE_EXIT` mark unsafe regions.  `FEV_MUT_LOAN` includes closure
 * captures and `IN_TASK_START` captures.
 *
 * Storage: `OwnState` and loan bitsets are kept per block entry, and
 * `facts_state`/`facts_loan_live` replay from the block entry to the point
 * instead of storing per-point bitsets.  `facts_loop_invalidated` returns,
 * for a loop header block, the roots assigned or Mut-loaned anywhere in the
 * loop (C.3a loop-entry invalidation). */

#include <stdio.h>

#include "base.h"
#include "srcmap.h"
#include "sir/bits.h"
#include "sir/sir.h"
#include "own.h"

typedef enum { FEV_MUT_LOAN, FEV_RAW_EXPOSE, FEV_ASSIGN, FEV_UNSAFE_ENTER, FEV_UNSAFE_EXIT } FactKind;
typedef struct { uint8_t kind; SirPt pt; SirLocal root; SirLoan loan; HirId hir; Pos pos; } FactEvent;
typedef struct BodyFacts BodyFacts;
const SirBody  *facts_body(const BodyFacts*);
const FactEvent *facts_at(const BodyFacts*, SirPt, uint32_t *n);       /* events recorded at this point */
OwnState facts_state(const BodyFacts*, SirPt, SirLocal);               /* State[P] before the point executes */
bool     facts_loan_live(const BodyFacts*, SirPt, SirLoan);            /* L[P] */
void     facts_loop_invalidated(const BodyFacts*, SirBlock header, Bits *roots);
/* storage: OwnState and loan bitsets per block entry; facts_state/facts_loan_live replay from the block entry to the point */
void     facts_dump(FILE*, const BodyFacts*);                           /* --dump-facts */

#endif
