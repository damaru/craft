#ifndef SC_SEMA_TCFG_H
#define SC_SEMA_TCFG_H

#include "base.h"

/* prim[] index order (fixed by tcfg_host's defaults):
   0 i8, 1 i16, 2 i32, 3 i64, 4 ptr, 5 f32, 6 f64, 7 char,
   8 bool, 9 fnptr, 10 usize, 11 isize, 12 c_char, 13 c_short,
   14 c_int, 15 c_long, 16 c_longlong, 17 c_ssize */
enum { BIND_NONE = 0, BIND_BUILTIN = 1, BIND_PATH = 2 };
enum { SIMD_PORTABLE = 0, SIMD_VECTOR_SIZE = 1 };

typedef struct TargetCfg { int arch, os, endian; uint32_t ptr_bits, usize_bits; bool hosted, debug, test_mode;
    int gc_binding, thread_binding, os_binding, math_binding; bool c_setjmp, c_stdio, c_stdlib, c_time, c_mem;
    int entropy; uint32_t poll_interval_ms; bool has[32]; struct { uint32_t size, align; } prim[24];
    /* added to the resolver's struct TargetCfg by lower task  */
    char *name;                                        /* preset name or file path */
    char *binding_path[4];                             /* PATH bindings (gc, thread, os, math) */
    bool c_char_signed; bool has_c_ssize; uint32_t max_align;
    char **cflags; uint32_t ncflags;
    char **link; uint32_t nlink;
    int simd;
    char **features; uint32_t nfeatures; } TargetCfg;

void tcfg_host(TargetCfg *);
int  tcfg_set(TargetCfg *, const char *key, const char *val);
void tcfg_text(const TargetCfg *, char *buf, size_t n);

#endif
