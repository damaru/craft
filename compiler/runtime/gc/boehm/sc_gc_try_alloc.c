#define GC_THREADS
#include <gc/gc.h>
#include "craft_gc.h"

void *sc_gc_try_alloc(size_t n) {
    sc_gc_init();
    return GC_MALLOC(n ? n : 1u);
}
