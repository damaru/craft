#define GC_THREADS
#include <gc/gc.h>
#include "craft_gc.h"

void sc_gc_thread_register(void) {
    struct GC_stack_base sb;
    sc_gc_init();
    if (!GC_thread_is_registered() && GC_get_stack_base(&sb) == GC_SUCCESS)
        (void)GC_register_my_thread(&sb);
}
