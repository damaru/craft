#define GC_THREADS
#include <gc/gc.h>
#include "safec_gc.h"

const int sc_gc_abi_1 = 1;

void sc_gc_init(void) {
    static int inited = 0;
    if (!inited) {
        GC_INIT();
        GC_allow_register_threads();
        inited = 1;
    }
}

void sc_gc_collect(void) {
    GC_gcollect();
}

size_t sc_gc_heap_size(void) {
    return GC_get_heap_size();
}
