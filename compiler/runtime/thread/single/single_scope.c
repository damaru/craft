#include "safec_thread.h"
#include "safec_trap.h"
#include "single.h"

#include <string.h>

typedef struct sc_s_task {
    struct sc_ctl ctl;
    sc_task_fn fn;
    void *env;
    int ran;
    struct sc_s_task *next;
} sc_s_task;

struct sc_scope_impl {
    int cancelled;
    uint64_t deadline;
    sc_s_task *head;
};

typedef char sc_s_chk_scope[(sizeof(struct sc_scope_impl) <= SC_SCOPE_SIZE) ? 1 : -1];
typedef char sc_s_chk_task[(sizeof(sc_s_task) <= SC_TASK_SIZE) ? 1 : -1];

static void run_task_inline(sc_s_task *pt) {
    struct sc_ctl *prev;
    if (!pt || pt->ran)
        return;
    pt->ran = 1;
    prev = sc_cur;
    pt->ctl.parent = prev;
    sc_cur = &pt->ctl;
    if (pt->fn)
        pt->fn(pt->env);
    if (pt->ctl.slot_dtor && pt->ctl.slot)
        pt->ctl.slot_dtor(pt->ctl.slot);
    sc_cur = prev;
}

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    memset(ps, 0, sizeof *ps);
    ps->deadline = deadline_ms;
}

void sc_scope_cancel(sc_scope_t *s) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    sc_s_task *cur;
    if (!ps)
        return;
    ps->cancelled = 1;
    for (cur = ps->head; cur; cur = cur->next)
        cur->ctl.cancelled = 1;
}

void sc_scope_exit(sc_scope_t *s) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    sc_s_task *cur;
    if (!ps)
        return;
    for (cur = ps->head; cur; cur = cur->next)
        run_task_inline(cur);
}

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    sc_s_task *pt = (sc_s_task *)t;
    memset(pt, 0, sizeof *pt);
    pt->fn = fn;
    pt->env = env;
    pt->ctl.scope = ps;
    pt->ctl.cancelled = ps->cancelled;
    pt->ctl.deadline = ps->deadline;
    pt->next = ps->head;
    ps->head = pt;
    return SC_OK;
}

int sc_task_join(sc_task_t *t) {
    sc_s_task *pt = (sc_s_task *)t;
    run_task_inline(pt);
    return (pt && pt->ctl.cancelled) ? SC_CANCELLED : SC_OK;
}

void sc_task_cancel(sc_task_t *t) {
    sc_s_task *pt = (sc_s_task *)t;
    if (pt) {
        pt->ctl.cancelled = 1;
        if (pt->ctl.hook) {
            void (*h)(void *) = pt->ctl.hook;
            void *a = pt->ctl.harg;
            pt->ctl.hook = NULL;
            pt->ctl.harg = NULL;
            h(a);
        }
    }
}

int sc_checkpoint(void) {
    return (sc_cur && sc_cur->cancelled) ? SC_CANCELLED : SC_OK;
}

int sc_sleep_ms(uint64_t ms) {
    (void)ms;
    return (sc_cur && sc_cur->cancelled) ? SC_CANCELLED : SC_OK;
}
