#include "c11_priv.h"

struct sc_chan {
    mtx_t mu;
    cnd_t not_empty;
    cnd_t not_full;
    unsigned char *buf;
    size_t elem_size;
    size_t cap;
    size_t head;
    size_t tail;
    size_t count;
    int closed;
};

int sc_chan_new(sc_chan_t **out, size_t elem_size, size_t elem_align, size_t cap) {
    sc_chan_t *c;
    (void)elem_align;
    if (!out)
        return SC_NOMEM;
    if (cap == 0)
        cap = 1;
    c = (sc_chan_t *)calloc(1, sizeof *c);
    if (!c)
        return SC_NOMEM;
    c->buf = (unsigned char *)calloc(cap, elem_size ? elem_size : 1);
    if (!c->buf) {
        free(c);
        return SC_NOMEM;
    }
    (void)mtx_init(&c->mu, mtx_plain);
    (void)cnd_init(&c->not_empty);
    (void)cnd_init(&c->not_full);
    c->elem_size = elem_size;
    c->cap = cap;
    *out = c;
    return SC_OK;
}

int sc_chan_send(sc_chan_t *c, const void *elem) {
    if (!c)
        return SC_CLOSED;
    mtx_lock(&c->mu);
    while (c->count == c->cap && !c->closed && !sc_task_cancelled())
        cnd_wait(&c->not_full, &c->mu);
    if (c->closed) {
        mtx_unlock(&c->mu);
        return SC_CLOSED;
    }
    if (sc_task_cancelled()) {
        mtx_unlock(&c->mu);
        return SC_CANCELLED;
    }
    if (c->elem_size && elem)
        memcpy(c->buf + c->tail * c->elem_size, elem, c->elem_size);
    c->tail = (c->tail + 1) % c->cap;
    c->count++;
    cnd_signal(&c->not_empty);
    mtx_unlock(&c->mu);
    return SC_OK;
}

int sc_chan_recv(sc_chan_t *c, void *out) {
    if (!c)
        return SC_CLOSED;
    mtx_lock(&c->mu);
    while (c->count == 0 && !c->closed && !sc_task_cancelled())
        cnd_wait(&c->not_empty, &c->mu);
    if (c->count == 0) {
        int rc = c->closed ? SC_CLOSED : SC_CANCELLED;
        mtx_unlock(&c->mu);
        return rc;
    }
    if (c->elem_size && out)
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
    c->head = (c->head + 1) % c->cap;
    c->count--;
    cnd_signal(&c->not_full);
    mtx_unlock(&c->mu);
    return SC_OK;
}

int sc_chan_try_recv(sc_chan_t *c, void *out) {
    if (!c)
        return SC_CLOSED;
    mtx_lock(&c->mu);
    if (c->count == 0) {
        int rc = c->closed ? SC_CLOSED : SC_BUSY;
        mtx_unlock(&c->mu);
        return rc;
    }
    if (c->elem_size && out)
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
    c->head = (c->head + 1) % c->cap;
    c->count--;
    cnd_signal(&c->not_full);
    mtx_unlock(&c->mu);
    return SC_OK;
}

static int chan_try_send(sc_chan_t *c, const void *elem) {
    if (!c)
        return SC_CLOSED;
    mtx_lock(&c->mu);
    if (c->closed) {
        mtx_unlock(&c->mu);
        return SC_CLOSED;
    }
    if (c->count == c->cap) {
        mtx_unlock(&c->mu);
        return SC_BUSY;
    }
    if (c->elem_size && elem)
        memcpy(c->buf + c->tail * c->elem_size, elem, c->elem_size);
    c->tail = (c->tail + 1) % c->cap;
    c->count++;
    cnd_signal(&c->not_empty);
    mtx_unlock(&c->mu);
    return SC_OK;
}

void sc_chan_close(sc_chan_t *c) {
    if (!c)
        return;
    mtx_lock(&c->mu);
    c->closed = 1;
    cnd_broadcast(&c->not_empty);
    cnd_broadcast(&c->not_full);
    mtx_unlock(&c->mu);
}

void sc_chan_free(sc_chan_t *c) {
    if (!c)
        return;
    cnd_destroy(&c->not_empty);
    cnd_destroy(&c->not_full);
    mtx_destroy(&c->mu);
    free(c->buf);
    free(c);
}

static atomic_uint g_select_rr = 0;

static int c11_select_impl(sc_select_arm *arms, size_t n, uint64_t timeout_ms,
                           int has_timeout, int has_default, int biased) {
    uint64_t deadline = has_timeout ? (sc_c11_now_ns() + timeout_ms * UINT64_C(1000000)) : 0;
    size_t start = (!biased && n) ? (atomic_fetch_add_explicit(&g_select_rr, 1u, memory_order_relaxed) % n) : 0;

    for (;;) {
        size_t k;
        if (sc_task_cancelled())
            return SC_SELECT_CANCELLED;
        for (k = 0; k < n; k++) {
            size_t i = (start + k) % n;
            if (!arms[i].chan)
                continue;
            if (arms[i].kind == SC_ARM_RECV) {
                int rc = sc_chan_try_recv(arms[i].chan, arms[i].buf);
                if (rc == SC_OK || rc == SC_CLOSED) {
                    arms[i].status = rc;
                    return (int)i;
                }
            } else if (arms[i].kind == SC_ARM_SEND) {
                int rc = chan_try_send(arms[i].chan, arms[i].buf);
                if (rc == SC_OK || rc == SC_CLOSED) {
                    arms[i].status = rc;
                    return (int)i;
                }
            }
        }
        if (has_default)
            return SC_SELECT_DEFAULT;
        if (has_timeout && sc_c11_now_ns() >= deadline)
            return SC_SELECT_TIMEOUT;
        (void)sc_sleep_ms(1);
    }
}

int sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    return c11_select_impl(arms, n, timeout_ms, has_timeout, has_default, 0);
}

int sc_select_biased(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    return c11_select_impl(arms, n, timeout_ms, has_timeout, has_default, 1);
}
