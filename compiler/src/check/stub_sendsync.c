#include "check.h"

/* M5 Send/Sync check at IN_TASK_START calls (E304).  Stub: a later stage
   replaces this file with sendsync_check.c. */
int sendsync_run(CheckCx *cx, const SirBody *b) {
    (void)cx;
    (void)b;
    return 0;
}
