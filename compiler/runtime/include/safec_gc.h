#ifndef SC_SAFEC_GC_H
#define SC_SAFEC_GC_H

#include <stddef.h>
#include <stdint.h>

#define SC_GC_ABI 1
extern const int sc_gc_abi_1;

void sc_gc_init(void);
void *sc_gc_alloc(size_t n);
void *sc_gc_try_alloc(size_t n);
void *sc_gc_alloc_traced(size_t n);
void *sc_gc_try_alloc_traced(size_t n);
void sc_gc_free_traced(void *p);
void sc_gc_thread_register(void);
void sc_gc_thread_unregister(void);
void sc_gc_collect(void);
size_t sc_gc_heap_size(void);

#endif
