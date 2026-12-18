#include "safec_thread.h"
#include "single.h"

void sc_task_slot_dtor(void (*dtor)(void *))
{
    sc_single_main.slot_dtor = dtor;
}
