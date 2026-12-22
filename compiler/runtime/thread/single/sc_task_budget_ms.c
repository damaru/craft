#include <stdint.h>
#include "craft_thread.h"
#include "single.h"

int64_t sc_task_budget_ms(void)
{
    return sc_s_task_budget_ms();
}
