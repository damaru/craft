#include <stddef.h>
#include "craft_thread.h"
#include "single.h"

struct sc_ctl sc_single_main;
struct sc_ctl *sc_cur = &sc_single_main;

void sc_thread_init(void)
{
    sc_single_main.cancelled = 0;
    sc_single_main.deadline = 0;
    sc_single_main.hook = NULL;
    sc_single_main.harg = NULL;
    sc_single_main.slot = NULL;
    sc_single_main.slot_dtor = NULL;
    sc_single_main.parent = NULL;
    sc_single_main.scope = NULL;
    sc_single_main.deadline_scope = NULL;
    sc_single_main.child_scopes = NULL;
    sc_cur = &sc_single_main;
}
