#ifndef SC_SIR_BOUNDS_H
#define SC_SIR_BOUNDS_H

#include "base.h"
#include "arena.h"
#include "sir.h"

/* Bounds-check proof results for one SIR body.
   A guard is emitted once in `at` (the loop preheader) before its
   terminator; every PJ_INDEX projection marked PJF_UNCHECKED is emitted as
   the unchecked tail form because its proof or guard covers it. */
enum { SIR_BOUNDS_COUNT = 0, SIR_BOUNDS_EXTENT = 1 };

typedef struct SirBoundsGuard {
    struct SirBoundsGuard *next;
    SirBlock at;
    SirPlace slice;          /* slice/array place prefix being indexed */
    SirLocal base;           /* SIR_NONE for the direct loop counter guard */
    SirOperand count;        /* loop bound operand */
    Pos pos;                 /* loop condition position: reported by a trap */
    uint8_t kind;            /* SIR_BOUNDS_COUNT or SIR_BOUNDS_EXTENT */
} SirBoundsGuard;

typedef struct SirBoundsPlan {
    SirBoundsGuard *head, *tail;
    uint32_t nguards;
    uint32_t elided;         /* checked index projections proven in bounds */
} SirBoundsPlan;

/* Analyze B for simple unsigned induction loops.  When MARK is true, the
   proven PJ_INDEX projections are marked PJF_UNCHECKED in B; the returned
   plan is allocated from A. */
SirBoundsPlan *sir_bounds_analyze(SirBody *b, Arena *a, bool mark);

#endif /* SC_SIR_BOUNDS_H */
