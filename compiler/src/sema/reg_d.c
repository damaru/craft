#include "sema/sugar.h"
#include "sema/tc.h"

/* typeck dispatch registration. Every typeck construct already has a static row:
   method calls go through HX_CALL (call.c -> check_method_call), index and
   range index through HX_INDEX/HX_SLICEOP, index assignment through HS_ASSIGN
   (assign.c -> index_assign/index_compound), comparisons through HX_BINARY
   (ops_bin.c -> check_compare), `?`/`or`/`or else` through HX_TRY/HX_OR/
   HX_ORELSE, and `for` through HS_FOR (loop.c -> check_for_iter). Adding a
   row for any of those here would be dead, so only the named slot is filled. */

const TcRow tc_rows_d[] = {
    { TC_SLOT_DEREF_ADJUST, TC_SLOT, { .expr = deref_adjust } },
    { 0, TC_EXPR, { .expr = 0 } }
};
