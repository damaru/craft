#include "craft_thread.h"
#include "single.h"

int sc_task_on_cancel(void (*hook)(void *), void *arg)
{
    struct sc_ctl *t = sc_cur != NULL ? sc_cur : &sc_single_main;

    if (t->cancelled != 0)
        return SC_CANCELLED;
    t->hook = hook;
    t->harg = arg;
    return SC_OK;
}
