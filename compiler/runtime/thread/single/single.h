#ifndef SC_SINGLE_H
#define SC_SINGLE_H

#include <stdint.h>

struct sc_scope_impl;

/* One task's control block.  The single binding runs the main task with
   sc_single_main and maintains sc_cur as the current task stack top. */
struct sc_ctl {
    int cancelled;
    uint64_t deadline;
    void (*hook)(void *);
    void *harg;
    void *slot;
    void (*slot_dtor)(void *);
    struct sc_ctl *parent;
    struct sc_scope_impl *scope;
};

extern struct sc_ctl sc_single_main;
extern struct sc_ctl *sc_cur;

#endif
