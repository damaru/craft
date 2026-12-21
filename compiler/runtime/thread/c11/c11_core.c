#include "c11_priv.h"

const int sc_thread_abi_1 = 1;

static tss_t g_cur_task_key;
static once_flag g_init_once = ONCE_FLAG_INIT;
static mtx_t g_cancel_mu;
static once_flag g_cancel_once = ONCE_FLAG_INIT;

static void init_tss_once(void) {
    (void)tss_create(&g_cur_task_key, NULL);
}

static void init_cancel_once(void) {
    (void)mtx_init(&g_cancel_mu, mtx_recursive);
}

static void cancel_lock(void) {
    call_once(&g_cancel_once, init_cancel_once);
    mtx_lock(&g_cancel_mu);
}

static void cancel_unlock(void) {
    mtx_unlock(&g_cancel_mu);
}

void sc_thread_init(void) {
    call_once(&g_init_once, init_tss_once);
}

sc_c11_task_t *sc_c11_cur_task(void) {
    call_once(&g_init_once, init_tss_once);
    return (sc_c11_task_t *)tss_get(g_cur_task_key);
}

uint64_t sc_c11_now_ns(void) {
    struct timespec ts;

    if (timespec_get(&ts, TIME_UTC) == 0)
        return 0;
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static void scope_cancel_impl(sc_c11_scope_t *sc);
static void tcb_cancel_impl(sc_c11_task_t *t);

/* Cancel one task and every scope opened inside it.  The caller holds
   g_cancel_mu. */
static void tcb_cancel_impl(sc_c11_task_t *t) {
    void (*hook)(void *) = NULL;
    void *arg = NULL;
    sc_c11_scope_t *cs;

    if (!t)
        return;
    atomic_store_explicit(&t->cancelled, 1, memory_order_release);
    if (t->cancel_hook) {
        hook = t->cancel_hook;
        arg = t->cancel_arg;
        t->cancel_hook = NULL;
        t->cancel_arg = NULL;
    }
    if (hook)
        hook(arg);
    for (cs = t->child_scopes; cs; cs = cs->next_child)
        scope_cancel_impl(cs);
}

static void scope_cancel_impl(sc_c11_scope_t *sc) {
    sc_c11_task_t *t;

    if (!sc || !sc->inited)
        return;
    mtx_lock(&sc->mu);
    sc->cancelled = 1;
    if (sc->body)
        tcb_cancel_impl(sc->body);
    for (t = sc->head; t; t = t->next)
        tcb_cancel_impl(t);
    cnd_broadcast(&sc->cv);
    mtx_unlock(&sc->mu);
}

void sc_scope_cancel(sc_scope_t *s) {
    cancel_lock();
    scope_cancel_impl((sc_c11_scope_t *)s);
    cancel_unlock();
}

static void scope_attach(sc_c11_task_t *owner, sc_c11_scope_t *sc) {
    sc->owner = owner;
    sc->next_child = owner->child_scopes;
    owner->child_scopes = sc;
}

static void scope_detach(sc_c11_scope_t *sc) {
    sc_c11_scope_t **pp;
    sc_c11_task_t *owner = sc->owner;

    if (!owner)
        return;
    for (pp = &owner->child_scopes; *pp; pp = &(*pp)->next_child) {
        if (*pp == sc) {
            *pp = sc->next_child;
            break;
        }
    }
    sc->next_child = NULL;
    sc->owner = NULL;
}

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_c11_task_t *parent;
    sc_c11_task_t *body;
    int cancelled = 0;

    sc_thread_init();
    memset(sc, 0, sizeof *sc);
    (void)mtx_init(&sc->mu, mtx_plain);
    (void)cnd_init(&sc->cv);
    sc->inited = 1;
    sc->deadline_ns = deadline_ms ? (sc_c11_now_ns() + deadline_ms * UINT64_C(1000000)) : 0;

    parent = sc_c11_cur_task();
    body = (sc_c11_task_t *)calloc(1, sizeof *body);
    if (!body)
        abort();
    atomic_init(&body->cancelled, 0);
    body->is_body = 1;
    body->scope = sc;
    body->parent = parent;

    cancel_lock();
    if (parent) {
        cancelled = atomic_load_explicit(&parent->cancelled, memory_order_acquire);
        body->deadline_ns = parent->deadline_ns;
        body->deadline_scope = parent->deadline_scope;
    }
    atomic_store_explicit(&body->cancelled, cancelled ? 1 : 0, memory_order_release);
    if (sc->deadline_ns &&
        (!body->deadline_ns || sc->deadline_ns < body->deadline_ns)) {
        body->deadline_ns = sc->deadline_ns;
        body->deadline_scope = sc;
    }
    if (cancelled)
        sc->cancelled = 1;
    sc->body = body;
    if (parent)
        scope_attach(parent, sc);
    (void)tss_set(g_cur_task_key, body);
    cancel_unlock();
}

void sc_scope_exit(sc_scope_t *s) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_c11_task_t *t, *body;

    if (!sc || !sc->inited)
        return;
    for (;;) {
        sc_c11_task_t *pending = NULL;

        cancel_lock();
        for (t = sc->head; t; t = t->next) {
            if (t->started && !t->joined) {
                pending = t;
                break;
            }
        }
        cancel_unlock();
        if (!pending)
            break;
        {
            int res = 0;

            (void)thrd_join(pending->thr, &res);
        }
        cancel_lock();
        pending->joined = 1;
        cancel_unlock();
    }

    cancel_lock();
    if (sc->owner)
        scope_detach(sc);
    body = sc->body;
    sc->body = NULL;
    sc->head = NULL;
    if (body) {
        sc_c11_task_t *parent = body->parent;

        if (body->slot_dtor && body->slot)
            body->slot_dtor(body->slot);
        (void)tss_set(g_cur_task_key, parent);
        free(body);
    }
    sc->inited = 0;
    cancel_unlock();
    cnd_destroy(&sc->cv);
    mtx_destroy(&sc->mu);
}

static int task_trampoline(void *arg) {
    sc_c11_task_t *t = (sc_c11_task_t *)arg;

    (void)tss_set(g_cur_task_key, t);
    if (t->fn)
        t->fn(t->env);
    if (t->slot_dtor && t->slot)
        t->slot_dtor(t->slot);
    (void)tss_set(g_cur_task_key, NULL);
    if (t->scope && t->scope->inited) {
        mtx_lock(&t->scope->mu);
        t->scope->active--;
        cnd_broadcast(&t->scope->cv);
        mtx_unlock(&t->scope->mu);
    }
    return 0;
}

int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_c11_task_t *tk = (sc_c11_task_t *)t;
    sc_c11_task_t *cur;

    sc_thread_init();
    memset(tk, 0, sizeof *tk);
    cur = sc_c11_cur_task();

    cancel_lock();
    if (cur) {
        atomic_init(&tk->cancelled,
                    atomic_load_explicit(&cur->cancelled, memory_order_acquire));
        tk->deadline_ns = cur->deadline_ns;
        tk->deadline_scope = cur->deadline_scope;
    } else {
        atomic_init(&tk->cancelled, 0);
    }
    if (sc) {
        mtx_lock(&sc->mu);
        if (sc->cancelled)
            atomic_store_explicit(&tk->cancelled, 1, memory_order_release);
        if (sc->deadline_ns &&
            (!tk->deadline_ns || sc->deadline_ns < tk->deadline_ns)) {
            tk->deadline_ns = sc->deadline_ns;
            tk->deadline_scope = sc;
        }
        tk->scope = sc;
        tk->fn = fn;
        tk->env = env;
        tk->next = sc->head;
        sc->head = tk;
        sc->active++;
        mtx_unlock(&sc->mu);
    } else {
        tk->scope = NULL;
        tk->fn = fn;
        tk->env = env;
    }
    if (thrd_create(&tk->thr, task_trampoline, tk) != thrd_success) {
        if (sc) {
            sc_c11_task_t **pp;

            mtx_lock(&sc->mu);
            for (pp = &sc->head; *pp; pp = &(*pp)->next) {
                if (*pp == tk) {
                    *pp = tk->next;
                    break;
                }
            }
            sc->active--;
            mtx_unlock(&sc->mu);
        }
        cancel_unlock();
        return SC_NOMEM;
    }
    tk->started = 1;
    cancel_unlock();
    return SC_OK;
}

int sc_task_join(sc_task_t *t) {
    sc_c11_task_t *tk = (sc_c11_task_t *)t;
    int res = 0;

    if (!tk || !tk->started || tk->joined)
        return SC_OK;
    (void)thrd_join(tk->thr, &res);
    tk->joined = 1;
    return atomic_load_explicit(&tk->cancelled, memory_order_acquire) ? SC_CANCELLED : SC_OK;
}

void sc_task_cancel(sc_task_t *t) {
    sc_c11_task_t *tk = (sc_c11_task_t *)t;

    if (!tk)
        return;
    cancel_lock();
    tcb_cancel_impl(tk);
    cancel_unlock();
}

static void expire_task(sc_c11_task_t *tk, sc_c11_scope_t *ds) {
    cancel_lock();
    if (ds)
        scope_cancel_impl(ds);
    if (tk)
        atomic_store_explicit(&tk->cancelled, 1, memory_order_release);
    cancel_unlock();
}

int sc_task_cancelled(void) {
    sc_c11_task_t *tk = sc_c11_cur_task();

    if (!tk)
        return 0;
    if (atomic_load_explicit(&tk->cancelled, memory_order_acquire))
        return 1;
    if (tk->deadline_ns && sc_c11_now_ns() >= tk->deadline_ns) {
        expire_task(tk, tk->deadline_scope);
        return 1;
    }
    return 0;
}

int64_t sc_task_budget_ms(void) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    uint64_t now;

    if (!tk || !tk->deadline_ns)
        return -1;
    now = sc_c11_now_ns();
    if (now >= tk->deadline_ns)
        return 0;
    return (int64_t)((tk->deadline_ns - now) / UINT64_C(1000000));
}

int sc_checkpoint(void) {
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_sleep_ms(uint64_t ms) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    uint64_t target = sc_c11_now_ns() + ms * UINT64_C(1000000);

    for (;;) {
        uint64_t now, end, slice, slice_ms;
        struct timespec req;
        uint64_t deadline;

        if (sc_task_cancelled())
            return SC_CANCELLED;
        now = sc_c11_now_ns();
        deadline = tk ? tk->deadline_ns : 0;
        end = target;
        if (deadline && deadline < end)
            end = deadline;
        if (now >= end) {
            if (deadline && now >= deadline) {
                expire_task(tk, tk ? tk->deadline_scope : NULL);
                return SC_CANCELLED;
            }
            return SC_OK;
        }
        slice = end - now;
        if (slice > UINT64_C(5000000))
            slice = UINT64_C(5000000);
        slice_ms = (slice + UINT64_C(999999)) / UINT64_C(1000000);
        if (slice_ms == 0)
            slice_ms = 1;
        req.tv_sec = (time_t)(slice_ms / 1000u);
        req.tv_nsec = (long)((slice_ms % 1000u) * UINT64_C(1000000));
        (void)thrd_sleep(&req, NULL);
    }
}

int sc_task_on_cancel(void (*hook)(void *), void *arg) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    int already;

    if (!tk)
        return SC_OK;
    cancel_lock();
    already = atomic_load_explicit(&tk->cancelled, memory_order_acquire);
    if (!already) {
        tk->cancel_hook = hook;
        tk->cancel_arg = arg;
    }
    cancel_unlock();
    return already ? SC_CANCELLED : SC_OK;
}

void sc_task_off_cancel(void) {
    sc_c11_task_t *tk = sc_c11_cur_task();

    if (!tk)
        return;
    cancel_lock();
    tk->cancel_hook = NULL;
    tk->cancel_arg = NULL;
    cancel_unlock();
}

void **sc_task_slot(void) {
    static void *main_slot = NULL;
    sc_c11_task_t *tk = sc_c11_cur_task();

    return tk ? &tk->slot : &main_slot;
}

void sc_task_slot_dtor(void (*dtor)(void *)) {
    sc_c11_task_t *tk = sc_c11_cur_task();

    if (tk)
        tk->slot_dtor = dtor;
}
