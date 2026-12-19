#define GC_THREADS
#include <gc/gc.h>
#include "safec_gc.h"

void sc_gc_init(void) {
    static int inited = 0;
    if (!inited) {
        GC_INIT();
        GC_allow_register_threads();
        inited = 1;
    }
}
