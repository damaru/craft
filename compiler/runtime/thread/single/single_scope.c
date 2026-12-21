#define _POSIX_C_SOURCE 200809L

#include "safec_thread.h"
#include "safec_trap.h"
#include "single.h"

#include <string.h>
#include <time.h>

typedef struct sc_s_task {
    struct sc_ctl ctl;
    sc_task_fn fn;
    void *env;
    int ran;
    struct sc_s_task *next;
} sc_s_task;

struct sc_scope_impl {
    int cancelled;
    int has_deadline;
    uint64_t deadline;
    sc_s_task *head;
    struct sc_ctl body;
    struct sc_ctl *owner;
    struct sc_scope_impl *next_child;
};

typedef char sc_s_chk_scope[(sizeof(struct sc_scope_impl) <= SC_SCOPE_SIZE) ? 1 : -1];
typedef char sc_s_chk_task[(sizeof(sc_s_task) <= SC_TASK_SIZE) ? 1 : -1];

uint64_t sc_s_now_ms(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000);
}

static void scope_cancel_impl(struct sc_scope_impl *ps);

static void ctl_cancel(struct sc_ctl *t) {
    void (*hook)(void *) = NULL;
    void *arg = NULL;
    struct sc_scope_impl *cs;

    if (!t)
        return;
    if (!t->cancelled) {
        t->cancelled = 1;
        if (t->hook) {
            hook = t->hook;
            arg = t->harg;
            t->hook = NULL;
            t->harg = NULL;
        }
    }
    if (hook)
        hook(arg);
    for (cs = t->child_scopes; cs; cs = cs->next_child)
        scope_cancel_impl(cs);
}

static void scope_cancel_impl(struct sc_scope_impl *ps) {
    sc_s_task *cur;

    if (!ps)
        return;
    ps->cancelled = 1;
    ctl_cancel(&ps->body);
    for (cur = ps->head; cur; cur = cur->next)
        ctl_cancel(&cur->ctl);
}

static void scope_attach(struct sc_ctl *owner, struct sc_scope_impl *ps) {
    ps->owner = owner;
    ps->next_child = owner->child_scopes;
    owner->child_scopes = ps;
}

static void scope_detach(struct sc_scope_impl *ps) {
    struct sc_scope_impl **pp;
    struct sc_ctl *owner = ps->owner;

    if (!owner)
        return;
    for (pp = &owner->child_scopes; *pp; pp = &(*pp)->next_child) {
        if (*pp == ps) {
            *pp = ps->next_child;
            break;
        }
    }
    ps->next_child = NULL;
    ps->owner = NULL;
}

int sc_s_task_cancelled(void) {
    struct sc_ctl *t = sc_cur;

    if (!t)
        return 0;
    if (t->cancelled)
        return 1;
    if (t->scope && t->deadline && sc_s_now_ms() >= t->deadline) {
        if (t->deadline_scope)
            scope_cancel_impl(t->deadline_scope);
        ctl_cancel(t);
        return 1;
    }
    return 0;
}

int64_t sc_s_task_budget_ms(void) {
    struct sc_ctl *t = sc_cur;

    if (!t || !t->deadline)
        return -1;
    {
        uint64_t now = sc_s_now_ms();

        if (now >= t->deadline)
            return 0;
        return (int64_t)(t->deadline - now);
    }
}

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
    struct sc_ctl *parent;
    struct sc_ctl *body;
    uint64_t eff = 0;
    struct sc_scope_impl *eff_scope = NULL;

    memset(ps, 0, sizeof *ps);
    if (deadline_ms > 0) {
        ps->has_deadline = 1;
        ps->deadline = sc_s_now_ms() + deadline_ms;
    }
    parent = sc_cur;
    body = &ps->body;
    memset(body, 0, sizeof *body);
    body->cancelled = parent ? parent->cancelled : 0;
    if (parent && parent->deadline) {
        eff = parent->deadline;
        eff_scope = parent->deadline_scope;
    }
    if (ps->has_deadline && (!eff || ps->deadline < eff)) {
        eff = ps->deadline;
        eff_scope = ps;
    }
    body->deadline = eff;
    body->deadline_scope = eff_scope;
    body->scope = ps;
    body->parent = parent;
    if (body->cancelled)
        ps->cancelled = 1;
    if (parent)
        scope_attach(parent, ps);
    sc_cur = &ps->body;
}

void sc_scope_exit(sc_scope_t *s) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    sc_s_task *cur;

    if (!ps)
        return;
    for (cur = ps->head; cur; cur = cur->next)
        run_task_inline(cur);
    if (ps->owner)
        scope_detach(ps);
    if (ps->body.slot_dtor && ps->body.slot)
        ps->body.slot_dtor(ps->body.slot);
    sc_cur = ps->body.parent;
}

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env) {
    struct sc_scope_impl *ps = (struct sc_scope_impl *)s;
    sc_s_task *pt = (sc_s_task *)t;
    struct sc_ctl *cur = sc_cur;

    memset(pt, 0, sizeof *pt);
    pt->fn = fn;
    pt->env = env;
    pt->ctl.scope = ps;
    pt->ctl.cancelled = (cur && cur->cancelled) ? 1 : (ps && ps->cancelled) ? 1 : 0;
    if (cur && cur->deadline) {
        pt->ctl.deadline = cur->deadline;
        pt->ctl.deadline_scope = cur->deadline_scope;
    }
    if (ps && ps->has_deadline &&
        (!pt->ctl.deadline || ps->deadline < pt->ctl.deadline)) {
        pt->ctl.deadline = ps->deadline;
        pt->ctl.deadline_scope = ps;
    }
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

    if (pt)
        ctl_cancel(&pt->ctl);
}

void sc_scope_cancel(sc_scope_t *s) {
    scope_cancel_impl((struct sc_scope_impl *)s);
}

int sc_checkpoint(void) {
    return sc_s_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_sleep_ms(uint64_t ms) {
    struct sc_ctl *t = sc_cur;
    uint64_t target = sc_s_now_ms() + ms;

    for (;;) {
        uint64_t now, end, slice;
        struct timespec req;

        if (sc_s_task_cancelled())
            return SC_CANCELLED;
        now = sc_s_now_ms();
        end = target;
        if (t && t->deadline && t->deadline < end)
            end = t->deadline;
        if (now >= end) {
            if (t && t->deadline && now >= t->deadline) {
                if (t->deadline_scope)
                    scope_cancel_impl(t->deadline_scope);
                ctl_cancel(t);
                return SC_CANCELLED;
            }
            if (now >= target)
                return SC_OK;
        }
        slice = end - now;
        if (slice > 10)
            slice = 10;
        req.tv_sec = (time_t)(slice / 1000u);
        req.tv_nsec = (long)((slice % 1000u) * 1000000u);
        (void)nanosleep(&req, NULL);
    }
}
