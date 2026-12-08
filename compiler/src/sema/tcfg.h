#ifndef SC_SEMA_TCFG_H
#define SC_SEMA_TCFG_H

#include "base.h"

typedef struct TargetCfg { int arch, os, endian; uint32_t ptr_bits, usize_bits; bool hosted, debug, test_mode;
    int gc_binding, thread_binding, os_binding, math_binding; bool c_setjmp, c_stdio, c_stdlib, c_time, c_mem;
    int entropy; uint32_t poll_interval_ms; bool has[32]; struct { uint32_t size, align; } prim[24]; } TargetCfg;

void tcfg_host(TargetCfg *);
int  tcfg_set(TargetCfg *, const char *key, const char *val);
void tcfg_text(const TargetCfg *, char *buf, size_t n);

#endif
