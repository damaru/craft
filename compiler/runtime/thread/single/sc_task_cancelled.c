#include "safec_thread.h"
#include "single.h"

int sc_task_cancelled(void)
{
    struct sc_ctl *t = sc_cur;

    if (t == NULL)
        return 0;
    return t->cancelled != 0;
}
