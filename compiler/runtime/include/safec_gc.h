#ifndef SC_SAFEC_GC_H
#define SC_SAFEC_GC_H

#include <stddef.h>

void sc_gc_init(void);
void *sc_gc_alloc(size_t n);
void *sc_gc_try_alloc(size_t n);
void *sc_gc_alloc_traced(size_t n);
void *sc_gc_try_alloc_traced(size_t n);
void sc_gc_free_traced(void *p);
void sc_gc_thread_register(void);
void sc_gc_thread_unregister(void);

#endif
