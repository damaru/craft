#include "posix_priv.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

const int sc_thread_abi_1 = 1;
pthread_mutex_t sc_p_init_mu = PTHREAD_MUTEX_INITIALIZER;

static pthread_key_t g_tcb_key;
static pthread_once_t g_key_once = PTHREAD_ONCE_INIT;
static sc_p_tcb g_main_tcb;
static int g_main_inited = 0;

static void make_tcb_key(void) {
    (void)pthread_key_create(&g_tcb_key, NULL);
}

uint64_t sc_p_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000);
}

void sc_p_abs_timespec(struct timespec *ts, uint64_t abs_ms) {
    ts->tv_sec = (time_t)(abs_ms / 1000u);
    ts->tv_nsec = (long)((abs_ms % 1000u) * 1000000u);
}

void sc_p_tcb_init(sc_p_tcb *t) {
    pthread_condattr_t ca;
    memset(t, 0, sizeof *t);
    pthread_mutex_init(&t->mu, NULL);
    pthread_condattr_init(&ca);
    pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
    pthread_cond_init(&t->cv, &ca);
    pthread_condattr_destroy(&ca);
}

void sc_p_tcb_destroy(sc_p_tcb *t) {
    if (t->slot_dtor && t->slot)
        t->slot_dtor(t->slot);
    pthread_cond_destroy(&t->cv);
    pthread_mutex_destroy(&t->mu);
}

void sc_p_tcb_cancel(sc_p_tcb *t) {
    void (*hook)(void *) = NULL;
    void *arg = NULL;

    if (!t)
        return;
    pthread_mutex_lock(&t->mu);
    if (!t->cancelled) {
        t->cancelled = 1;
        if (t->cancel_hook) {
            hook = t->cancel_hook;
            arg = t->cancel_arg;
            t->cancel_hook = NULL;
            t->cancel_arg = NULL;
            t->hook_running = 1;
        }
        pthread_cond_broadcast(&t->cv);
    }
    pthread_mutex_unlock(&t->mu);

    if (hook) {
        hook(arg);
        pthread_mutex_lock(&t->mu);
        t->hook_running = 0;
        pthread_cond_broadcast(&t->cv);
        pthread_mutex_unlock(&t->mu);
    }
}

sc_p_tcb *sc_p_self(void) {
    sc_p_tcb *t;

    pthread_once(&g_key_once, make_tcb_key);
    t = (sc_p_tcb *)pthread_getspecific(g_tcb_key);
    if (!t) {
        pthread_mutex_lock(&sc_p_init_mu);
        if (!g_main_inited) {
            sc_p_tcb_init(&g_main_tcb);
            g_main_inited = 1;
        }
        pthread_mutex_unlock(&sc_p_init_mu);
        pthread_setspecific(g_tcb_key, &g_main_tcb);
        t = &g_main_tcb;
    }
    return t;
}

void sc_thread_init(void) {
    (void)sc_p_self();
}

int sc_task_cancelled(void) {
    sc_p_tcb *t = sc_p_self();
    int c;
    pthread_mutex_lock(&t->mu);
    if (!t->cancelled && t->has_deadline && sc_p_now_ms() >= t->deadline_ms)
        t->cancelled = 1;
    c = t->cancelled;
    pthread_mutex_unlock(&t->mu);
    return c;
}

int64_t sc_task_budget_ms(void) {
    sc_p_tcb *t = sc_p_self();
    int64_t res = -1;
    pthread_mutex_lock(&t->mu);
    if (t->has_deadline) {
        uint64_t now = sc_p_now_ms();
        res = (now >= t->deadline_ms) ? 0 : (int64_t)(t->deadline_ms - now);
    }
    pthread_mutex_unlock(&t->mu);
    return res;
}

int sc_task_on_cancel(void (*hook)(void *), void *arg) {
    sc_p_tcb *t = sc_p_self();
    int already;
    pthread_mutex_lock(&t->mu);
    already = t->cancelled;
    if (!already) {
        t->cancel_hook = hook;
        t->cancel_arg = arg;
    }
    pthread_mutex_unlock(&t->mu);
    if (already && hook)
        hook(arg);
    return already ? SC_CANCELLED : SC_OK;
}

void sc_task_off_cancel(void) {
    sc_p_tcb *t = sc_p_self();
    pthread_mutex_lock(&t->mu);
    t->cancel_hook = NULL;
    t->cancel_arg = NULL;
    while (t->hook_running)
        pthread_cond_wait(&t->cv, &t->mu);
    pthread_mutex_unlock(&t->mu);
}

void **sc_task_slot(void) {
    return &sc_p_self()->slot;
}

void sc_task_slot_dtor(void (*dtor)(void *)) {
    sc_p_self()->slot_dtor = dtor;
}

int sc_checkpoint(void) {
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_sleep_ms(uint64_t ms) {
    sc_p_tcb *t = sc_p_self();
    uint64_t target = sc_p_now_ms() + ms;
    int rc = SC_OK;

    pthread_mutex_lock(&t->mu);
    if (t->has_deadline && t->deadline_ms < target)
        target = t->deadline_ms;
    while (!t->cancelled) {
        uint64_t now = sc_p_now_ms();
        if (now >= target)
            break;
        {
            struct timespec ts;
            sc_p_abs_timespec(&ts, target);
            (void)pthread_cond_timedwait(&t->cv, &t->mu, &ts);
        }
    }
    if (t->cancelled || (t->has_deadline && sc_p_now_ms() >= t->deadline_ms)) {
        t->cancelled = 1;
        rc = SC_CANCELLED;
    }
    pthread_mutex_unlock(&t->mu);
    return rc;
}

/* Scope and Task execution with weak GC thread registration hooks (M8 Req 14/21). */
__extension__ __attribute__((weak)) extern void sc_gc_thread_register(void);
__extension__ __attribute__((weak)) extern void sc_gc_thread_unregister(void);

static void *task_trampoline(void *arg) {
    sc_p_task *pt = (sc_p_task *)arg;
    pthread_once(&g_key_once, make_tcb_key);
    pthread_setspecific(g_tcb_key, pt->tcb);
    if (sc_gc_thread_register)
        sc_gc_thread_register();
    pt->fn(pt->env);
    if (sc_gc_thread_unregister)
        sc_gc_thread_unregister();
    return NULL;
}

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms) {
    sc_p_scope *ps = (sc_p_scope *)s;
    memset(ps, 0, sizeof *ps);
    pthread_mutex_init(&ps->mu, NULL);
    ps->inited = 1;
    if (deadline_ms > 0) {
        ps->has_deadline = 1;
        ps->deadline_ms = sc_p_now_ms() + deadline_ms;
    }
}

void sc_scope_cancel(sc_scope_t *s) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_task *cur;

    if (!ps || !ps->inited)
        return;
    pthread_mutex_lock(&ps->mu);
    ps->cancelled = 1;
    cur = ps->head;
    pthread_mutex_unlock(&ps->mu);
    while (cur) {
        sc_p_tcb_cancel(cur->tcb);
        cur = cur->next;
    }
}

void sc_scope_exit(sc_scope_t *s) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_task *cur;

    if (!ps || !ps->inited)
        return;
    cur = ps->head;
    while (cur) {
        sc_p_task *nxt = cur->next;
        if (cur->started && !cur->joined) {
            (void)pthread_join(cur->th, NULL);
            cur->joined = 1;
        }
        if (cur->tcb) {
            sc_p_tcb_destroy(cur->tcb);
            free(cur->tcb);
            cur->tcb = NULL;
        }
        cur = nxt;
    }
    pthread_mutex_destroy(&ps->mu);
    ps->inited = 0;
}

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_task *pt = (sc_p_task *)t;
    sc_p_tcb *tcb;

    memset(pt, 0, sizeof *pt);
    tcb = (sc_p_tcb *)malloc(sizeof *tcb);
    if (!tcb)
        return SC_NOMEM;
    sc_p_tcb_init(tcb);
    if (ps->has_deadline) {
        tcb->has_deadline = 1;
        tcb->deadline_ms = ps->deadline_ms;
    }
    if (ps->cancelled)
        tcb->cancelled = 1;

    pt->fn = fn;
    pt->env = env;
    pt->tcb = tcb;

    pthread_mutex_lock(&ps->mu);
    pt->next = ps->head;
    ps->head = pt;
    pthread_mutex_unlock(&ps->mu);

    if (pthread_create(&pt->th, NULL, task_trampoline, pt) != 0) {
        sc_p_tcb_destroy(tcb);
        free(tcb);
        pt->tcb = NULL;
        return SC_NOMEM;
    }
    pt->started = 1;
    return SC_OK;
}

int sc_task_join(sc_task_t *t) {
    sc_p_task *pt = (sc_p_task *)t;
    if (!pt || !pt->started || pt->joined)
        return SC_OK;
    (void)pthread_join(pt->th, NULL);
    pt->joined = 1;
    return (pt->tcb && pt->tcb->cancelled) ? SC_CANCELLED : SC_OK;
}

void sc_task_cancel(sc_task_t *t) {
    sc_p_task *pt = (sc_p_task *)t;
    if (pt && pt->tcb)
        sc_p_tcb_cancel(pt->tcb);
}
