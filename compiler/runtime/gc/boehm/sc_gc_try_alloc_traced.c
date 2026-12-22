#define GC_THREADS
#include <gc/gc.h>
#include "craft_gc.h"

void *sc_gc_try_alloc_traced(size_t n) {
    sc_gc_init();
    return GC_MALLOC_UNCOLLECTABLE(n ? n : 1u);
}
