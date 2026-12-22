#define GC_THREADS
#include <gc/gc.h>
#include "craft_gc.h"

void sc_gc_thread_unregister(void) {
    if (GC_thread_is_registered())
        (void)GC_unregister_my_thread();
}
