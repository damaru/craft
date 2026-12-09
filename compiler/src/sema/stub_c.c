#include "sema/tc.h"

/* M3c replaces this file with reg_c.c; the sentinel row keeps the table empty
   for now and lets the dispatcher fall back to E399. */
const TcRow tc_rows_c[] = { { 0, TC_EXPR, { .expr = 0 } } };
