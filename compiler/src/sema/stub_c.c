#include "sema/closure.h"
#include "sema/pat_int.h"
#include "sema/tc.h"

/* M3c replaces this file with reg_c.c; until then the rows that have landed are
   registered here, and the sentinel keeps everything else falling back to E399.
   C08: destructuring declarations.  C10: closure literals. */
const TcRow tc_rows_c[] = {
    { TC_SLOT_LET_PAT, TC_SLOT, { .let_pat = check_let_pat } },
    { HX_CLOSURE, TC_EXPR, { .expr = check_closure } },
    { 0, TC_EXPR, { .expr = 0 } }
};
