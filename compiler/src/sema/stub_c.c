#include "sema/pat_int.h"
#include "sema/tc.h"

/* M3c replaces this file with reg_c.c; C08 fills the destructuring-declaration
   slot directly here, and the sentinel keeps the rest falling back to E399. */
const TcRow tc_rows_c[] = {
    { TC_SLOT_LET_PAT, TC_SLOT, { .let_pat = check_let_pat } },
    { 0, TC_EXPR, { .expr = 0 } }
};
