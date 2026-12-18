#include <stdint.h>
#include "safec_thread.h"
#include "single.h"

int64_t sc_task_budget_ms(void)
{
    /* The main task is outside any scope and has no deadline. */
    (void)sc_cur;
    return -1;
}
