#include "craft_thread.h"
#include "single.h"

void sc_task_slot_dtor(void (*dtor)(void *))
{
    struct sc_ctl *t = sc_cur != NULL ? sc_cur : &sc_single_main;

    t->slot_dtor = dtor;
}
