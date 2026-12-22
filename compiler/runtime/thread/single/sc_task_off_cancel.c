#include "craft_thread.h"
#include "single.h"

void sc_task_off_cancel(void)
{
    struct sc_ctl *t = sc_cur != NULL ? sc_cur : &sc_single_main;

    t->hook = NULL;
    t->harg = NULL;
}
