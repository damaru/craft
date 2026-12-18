#ifndef SC_DRIVER_SUMRY_H
#define SC_DRIVER_SUMRY_H

#include "base.h"
#include "arena.h"

/* sumry.h: THE summary data model and the @fnsum section writer/reader. M8g adds capability
   analysis (E214, linked set checks) on top of it and must not redefine Summary. */
typedef enum { CAP_THREAD, CAP_OS, CAP_FS, CAP_PROC, CAP_NET, CAP_TIME, CAP_GC, CAP_MATH,
               CAP_C_SETJMP, CAP_C_STDIO, CAP_C_STDLIB, CAP_C_TIME, CAP_COUNT } Cap;
typedef struct Summary Summary;
Summary *summary_new(Arena *a);
void summary_fn(Summary *s, const char *cname);                    /* start a function */
void summary_use(Summary *s, Cap c);                               /* the current function uses c directly */
void summary_call(Summary *s, const char *callee_cname);           /* call edge; taking an address counts */
Cap summary_leaf_cap(const char *foreign_cname);                   /* sc_os_ -> CAP_OS ... or CAP_COUNT (stub table) */
typedef Cap (*LeafCapFn)(const char *foreign_cname);
void summary_set_leaf_fn(LeafCapFn fn);                            /* M8g installs its capmap (exact libc names) */
void sci_m6_register(void);                                        /* iface_register_kind for @fnsum, @layout, @cexports */

/* Read accessors over a built Summary.  `summary_fn_own` returns a bitmask
   with bit (1u << cap) set for each capability the function uses directly;
   edges are callee C names in insertion order. */
uint32_t summary_nfn(const Summary *s);
const char *summary_fn_name(const Summary *s, uint32_t fn);
uint32_t summary_fn_own(const Summary *s, uint32_t fn);
uint32_t summary_fn_nedges(const Summary *s, uint32_t fn);
const char *summary_fn_edge(const Summary *s, uint32_t fn, uint32_t edge);

#endif
