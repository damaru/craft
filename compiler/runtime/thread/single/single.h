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
    struct sc_scope_impl *deadline_scope;
    struct sc_scope_impl *child_scopes;
};

extern struct sc_ctl sc_single_main;
extern struct sc_ctl *sc_cur;

uint64_t sc_s_now_ms(void);
int sc_s_task_cancelled(void);
int64_t sc_s_task_budget_ms(void);

#endif
