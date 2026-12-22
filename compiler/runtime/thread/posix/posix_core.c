#include "posix_priv.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

const int sc_thread_abi_1 = 1;
pthread_mutex_t sc_p_init_mu = PTHREAD_MUTEX_INITIALIZER;

static pthread_key_t g_tcb_key;
static pthread_once_t g_key_once = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_cancel_mu;
static pthread_once_t g_cancel_once = PTHREAD_ONCE_INIT;
static sc_p_tcb g_main_tcb;
static int g_main_inited = 0;

static void make_tcb_key(void) {
    (void)pthread_key_create(&g_tcb_key, NULL);
}

static void make_cancel_mu(void) {
    pthread_mutexattr_t a;

    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&g_cancel_mu, &a);
    pthread_mutexattr_destroy(&a);
}

static void cancel_lock(void) {
    pthread_once(&g_cancel_once, make_cancel_mu);
    pthread_mutex_lock(&g_cancel_mu);
}

static void cancel_unlock(void) {
    pthread_mutex_unlock(&g_cancel_mu);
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

static void scope_cancel_impl(sc_p_scope *ps);
static void tcb_cancel_impl(sc_p_tcb *t);

/* Cancel one task and every scope opened inside it. The caller holds
   g_cancel_mu. */
static void tcb_cancel_impl(sc_p_tcb *t) {
    void (*hook)(void *) = NULL;
    void *arg = NULL;
    sc_p_scope *cs;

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
    for (cs = t->child_scopes; cs; cs = cs->next_child)
        scope_cancel_impl(cs);
}

void sc_p_tcb_cancel(sc_p_tcb *t) {
    cancel_lock();
    tcb_cancel_impl(t);
    cancel_unlock();
}

static void scope_cancel_impl(sc_p_scope *ps) {
    sc_p_task *cur;

    if (!ps || !ps->inited)
        return;
    pthread_mutex_lock(&ps->mu);
    ps->cancelled = 1;
    if (ps->body)
        tcb_cancel_impl(ps->body);
    for (cur = ps->head; cur; cur = cur->next)
        tcb_cancel_impl(cur->tcb);
    pthread_mutex_unlock(&ps->mu);
}

void sc_scope_cancel(sc_scope_t *s) {
    cancel_lock();
    scope_cancel_impl((sc_p_scope *)s);
    cancel_unlock();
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

/* A task whose effective deadline has passed cancels the scope that set that
   deadline, which cancels every task and nested scope in it (spec/bindings.md
   §2.4, Q144, Q197). */
static void expire_task(sc_p_tcb *t, sc_p_scope *ds) {
    cancel_lock();
    if (ds)
        scope_cancel_impl(ds);
    pthread_mutex_lock(&t->mu);
    if (!t->cancelled) {
        t->cancelled = 1;
        pthread_cond_broadcast(&t->cv);
    }
    pthread_mutex_unlock(&t->mu);
    cancel_unlock();
}

int sc_task_cancelled(void) {
    sc_p_tcb *t = sc_p_self();
    int c = 0, expire = 0;
    sc_p_scope *ds = NULL;

    pthread_mutex_lock(&t->mu);
    if (t->cancelled)
        c = 1;
    else if (t->has_deadline && t->scope && sc_p_now_ms() >= t->deadline_ms) {
        expire = 1;
        ds = t->deadline_scope;
    }
    pthread_mutex_unlock(&t->mu);
    if (expire) {
        expire_task(t, ds);
        c = 1;
    }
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
    int rc = SC_OK, expire = 0;
    sc_p_scope *ds = NULL;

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
    if (t->cancelled)
        rc = SC_CANCELLED;
    else if (t->has_deadline && sc_p_now_ms() >= t->deadline_ms) {
        expire = 1;
        ds = t->deadline_scope;
        rc = SC_CANCELLED;
    }
    pthread_mutex_unlock(&t->mu);
    if (expire)
        expire_task(t, ds);
    return rc;
}

/* Scope and Task execution with weak GC thread registration hooks (link Req 14/21). */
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

static void scope_attach(sc_p_tcb *owner, sc_p_scope *ps) {
    ps->owner = owner;
    ps->next_child = owner->child_scopes;
    owner->child_scopes = ps;
}

static void scope_detach(sc_p_scope *ps) {
    sc_p_scope **pp;
    sc_p_tcb *owner = ps->owner;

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

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_tcb *parent;
    sc_p_tcb *body;
    int cancelled = 0;

    memset(ps, 0, sizeof *ps);
    pthread_mutex_init(&ps->mu, NULL);
    ps->inited = 1;
    if (deadline_ms > 0) {
        ps->has_deadline = 1;
        ps->deadline_ms = sc_p_now_ms() + deadline_ms;
    }

    parent = sc_p_self();
    body = (sc_p_tcb *)malloc(sizeof *body);
    if (!body)
        return;
    sc_p_tcb_init(body);
    body->is_body = 1;
    body->scope = ps;
    body->parent_body = parent;

    cancel_lock();
    /* The scope body is a task: it inherits the enclosing task's flag and
       effective deadline, and its own timeout replaces the deadline when
       earlier. */
    pthread_mutex_lock(&parent->mu);
    cancelled = parent->cancelled;
    body->cancelled = cancelled;
    body->has_deadline = parent->has_deadline;
    body->deadline_ms = parent->deadline_ms;
    body->deadline_scope = parent->deadline_scope;
    pthread_mutex_unlock(&parent->mu);
    if (ps->has_deadline && (!body->has_deadline || ps->deadline_ms < body->deadline_ms)) {
        body->has_deadline = 1;
        body->deadline_ms = ps->deadline_ms;
        body->deadline_scope = ps;
    }
    if (cancelled)
        ps->cancelled = 1;
    ps->body = body;
    scope_attach(parent, ps);
    pthread_setspecific(g_tcb_key, body);
    cancel_unlock();
}

void sc_scope_exit(sc_scope_t *s) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_tcb *body;
    sc_p_task *cur, *next;

    if (!ps || !ps->inited)
        return;
    /* Join every started child before releasing its storage. Cancellation
       may run concurrently; it only reads the list under g_cancel_mu and
       never frees a task. */
    for (;;) {
        sc_p_task *pending = NULL;

        cancel_lock();
        for (cur = ps->head; cur; cur = cur->next) {
            if (cur->started && !cur->joined) {
                pending = cur;
                break;
            }
        }
        cancel_unlock();
        if (!pending)
            break;
        (void)pthread_join(pending->th, NULL);
        cancel_lock();
        pending->joined = 1;
        cancel_unlock();
    }

    cancel_lock();
    if (ps->owner)
        scope_detach(ps);
    body = ps->body;
    ps->body = NULL;
    cur = ps->head;
    ps->head = NULL;
    while (cur) {
        next = cur->next;
        if (cur->tcb) {
            /* Run the task's slot destructor with its own task context so a
               wake object sees and clears its own slot. */
            pthread_setspecific(g_tcb_key, cur->tcb);
            sc_p_tcb_destroy(cur->tcb);
            free(cur->tcb);
            cur->tcb = NULL;
        }
        cur->next = NULL;
        cur = next;
    }
    if (body) {
        sc_p_tcb *parent = body->parent_body;

        pthread_setspecific(g_tcb_key, body);
        sc_p_tcb_destroy(body);
        free(body);
        pthread_setspecific(g_tcb_key, parent);
    }
    ps->inited = 0;
    cancel_unlock();
    pthread_mutex_destroy(&ps->mu);
}

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env) {
    sc_p_scope *ps = (sc_p_scope *)s;
    sc_p_task *pt = (sc_p_task *)t;
    sc_p_tcb *tcb, *cur;

    memset(pt, 0, sizeof *pt);
    tcb = (sc_p_tcb *)malloc(sizeof *tcb);
    if (!tcb)
        return SC_NOMEM;
    sc_p_tcb_init(tcb);
    cur = sc_p_self();

    cancel_lock();
    pthread_mutex_lock(&cur->mu);
    tcb->cancelled = cur->cancelled;
    tcb->has_deadline = cur->has_deadline;
    tcb->deadline_ms = cur->deadline_ms;
    tcb->deadline_scope = cur->deadline_scope;
    pthread_mutex_unlock(&cur->mu);

    tcb->scope = ps;
    if (ps) {
        pthread_mutex_lock(&ps->mu);
        if (ps->cancelled)
            tcb->cancelled = 1;
        if (ps->has_deadline &&
            (!tcb->has_deadline || ps->deadline_ms < tcb->deadline_ms)) {
            tcb->has_deadline = 1;
            tcb->deadline_ms = ps->deadline_ms;
            tcb->deadline_scope = ps;
        }
        pt->fn = fn;
        pt->env = env;
        pt->tcb = tcb;
        pt->next = ps->head;
        ps->head = pt;
        pthread_mutex_unlock(&ps->mu);
    } else {
        pt->fn = fn;
        pt->env = env;
        pt->tcb = tcb;
    }

    if (pthread_create(&pt->th, NULL, task_trampoline, pt) != 0) {
        if (ps) {
            sc_p_task **pp;

            pthread_mutex_lock(&ps->mu);
            for (pp = &ps->head; *pp; pp = &(*pp)->next) {
                if (*pp == pt) {
                    *pp = pt->next;
                    break;
                }
            }
            pthread_mutex_unlock(&ps->mu);
        }
        sc_p_tcb_destroy(tcb);
        free(tcb);
        pt->tcb = NULL;
        cancel_unlock();
        return SC_NOMEM;
    }
    pt->started = 1;
    cancel_unlock();
    return SC_OK;
}

int sc_task_join(sc_task_t *t) {
    sc_p_task *pt = (sc_p_task *)t;
    int cancelled = 0;

    if (!pt || !pt->started || pt->joined)
        return SC_OK;
    (void)pthread_join(pt->th, NULL);
    pt->joined = 1;
    if (pt->tcb) {
        pthread_mutex_lock(&pt->tcb->mu);
        cancelled = pt->tcb->cancelled;
        pthread_mutex_unlock(&pt->tcb->mu);
    }
    return cancelled ? SC_CANCELLED : SC_OK;
}

void sc_task_cancel(sc_task_t *t) {
    sc_p_task *pt = (sc_p_task *)t;

    if (pt && pt->tcb)
        sc_p_tcb_cancel(pt->tcb);
}
