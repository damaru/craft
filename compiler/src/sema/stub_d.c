#include "sema/tc.h"

/* M3d replaces this file with reg_d.c; the sentinel row keeps the table empty
   for now and lets the dispatcher fall back to E399. */
const TcRow tc_rows_d[] = { { 0, TC_EXPR, { .expr = 0 } } };
