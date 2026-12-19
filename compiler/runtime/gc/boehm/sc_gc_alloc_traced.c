#define GC_THREADS
#include <gc/gc.h>
#include "safec_gc.h"
#include "safec_trap.h"

void *sc_gc_alloc_traced(size_t n) {
    void *p;
    sc_gc_init();
    p = GC_MALLOC_UNCOLLECTABLE(n ? n : 1u);
    if (!p)
        sc_trap("gc", 0, 0, SC_TRAP_ALLOC);
    return p;
}
