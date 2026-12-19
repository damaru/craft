#define GC_THREADS
#include <gc/gc.h>
#include "safec_gc.h"

void sc_gc_free_traced(void *p) {
    if (p)
        GC_FREE(p);
}
