#include "c11_priv.h"

const int sc_thread_abi_1 = 1;

static tss_t g_cur_task_key;
static once_flag g_init_once = ONCE_FLAG_INIT;

static void init_tss_once(void) {
    (void)tss_create(&g_cur_task_key, NULL);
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

void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_thread_init();
    memset(sc, 0, sizeof *sc);
    (void)mtx_init(&sc->mu, mtx_plain);
    (void)cnd_init(&sc->cv);
    sc->inited = 1;
    sc->deadline_ns = deadline_ms ? (sc_c11_now_ns() + deadline_ms * UINT64_C(1000000)) : 0;
}

void sc_scope_cancel(sc_scope_t *s) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_c11_task_t *t;
    if (!sc || !sc->inited)
        return;
    mtx_lock(&sc->mu);
    sc->cancelled = 1;
    for (t = sc->head; t; t = t->next) {
        atomic_store_explicit(&t->cancelled, 1, memory_order_release);
        if (t->cancel_hook)
            t->cancel_hook(t->cancel_arg);
    }
    cnd_broadcast(&sc->cv);
    mtx_unlock(&sc->mu);
}

void sc_scope_exit(sc_scope_t *s) {
    sc_c11_scope_t *sc = (sc_c11_scope_t *)s;
    sc_c11_task_t *t;
    if (!sc || !sc->inited)
        return;
    for (t = sc->head; t; t = t->next) {
        if (t->started && !t->joined) {
            int res = 0;
            (void)thrd_join(t->thr, &res);
            t->joined = 1;
        }
    }
    cnd_destroy(&sc->cv);
    mtx_destroy(&sc->mu);
    sc->inited = 0;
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
    sc_thread_init();
    memset(tk, 0, sizeof *tk);
    atomic_init(&tk->cancelled, (sc && sc->cancelled) ? 1 : 0);
    tk->scope = sc;
    tk->deadline_ns = sc ? sc->deadline_ns : 0;
    tk->fn = fn;
    tk->env = env;
    if (sc && sc->inited) {
        mtx_lock(&sc->mu);
        tk->next = sc->head;
        sc->head = tk;
        sc->active++;
        mtx_unlock(&sc->mu);
    }
    if (thrd_create(&tk->thr, task_trampoline, tk) != thrd_success) {
        if (sc && sc->inited) {
            mtx_lock(&sc->mu);
            sc->active--;
            mtx_unlock(&sc->mu);
        }
        return SC_NOMEM;
    }
    tk->started = 1;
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
    atomic_store_explicit(&tk->cancelled, 1, memory_order_release);
    if (tk->cancel_hook)
        tk->cancel_hook(tk->cancel_arg);
}

int sc_task_cancelled(void) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    if (!tk)
        return 0;
    if (atomic_load_explicit(&tk->cancelled, memory_order_acquire))
        return 1;
    if (tk->deadline_ns && sc_c11_now_ns() >= tk->deadline_ns)
        return 1;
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
    struct timespec req;
    if (sc_task_cancelled())
        return SC_CANCELLED;
    req.tv_sec = (time_t)(ms / 1000u);
    req.tv_nsec = (long)((ms % 1000u) * UINT64_C(1000000));
    (void)thrd_sleep(&req, NULL);
    return sc_task_cancelled() ? SC_CANCELLED : SC_OK;
}

int sc_task_on_cancel(void (*hook)(void *), void *arg) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    if (!tk)
        return SC_OK;
    tk->cancel_hook = hook;
    tk->cancel_arg = arg;
    return SC_OK;
}

void sc_task_off_cancel(void) {
    sc_c11_task_t *tk = sc_c11_cur_task();
    if (tk) {
        tk->cancel_hook = NULL;
        tk->cancel_arg = NULL;
    }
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
