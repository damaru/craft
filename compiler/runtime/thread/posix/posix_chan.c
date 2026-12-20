#include "posix_priv.h"

#include <stdlib.h>
#include <string.h>

struct sc_chan {
    pthread_mutex_t mu;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
    unsigned char *buf;
    size_t elem_size;
    size_t cap;
    size_t head;
    size_t len;
    int closed;
};

int sc_chan_new(sc_chan_t **out, size_t elem_size, size_t elem_align, size_t cap) {
    sc_chan_t *c;
    (void)elem_align;
    if (!out)
        return SC_NOMEM;
    c = (sc_chan_t *)calloc(1, sizeof *c);
    if (!c)
        return SC_NOMEM;
    c->elem_size = elem_size ? elem_size : 1u;
    c->cap = cap ? cap : 1u;
    c->buf = (unsigned char *)calloc(c->cap, c->elem_size);
    if (!c->buf) {
        free(c);
        return SC_NOMEM;
    }
    pthread_mutex_init(&c->mu, NULL);
    pthread_cond_init(&c->not_empty, NULL);
    pthread_cond_init(&c->not_full, NULL);
    *out = c;
    return SC_OK;
}

int sc_chan_send(sc_chan_t *c, const void *elem) {
    int rc = SC_OK;
    if (sc_task_cancelled())
        return SC_CANCELLED;
    pthread_mutex_lock(&c->mu);
    while (!c->closed && c->len == c->cap && !sc_task_cancelled())
        pthread_cond_wait(&c->not_full, &c->mu);
    if (sc_task_cancelled()) {
        rc = SC_CANCELLED;
    } else if (c->closed) {
        rc = SC_CLOSED;
    } else {
        size_t tail = (c->head + c->len) % c->cap;
        memcpy(c->buf + tail * c->elem_size, elem, c->elem_size);
        c->len++;
        pthread_cond_signal(&c->not_empty);
    }
    pthread_mutex_unlock(&c->mu);
    return rc;
}

int sc_chan_recv(sc_chan_t *c, void *out) {
    int rc = SC_OK;
    if (sc_task_cancelled())
        return SC_CANCELLED;
    pthread_mutex_lock(&c->mu);
    while (c->len == 0 && !c->closed && !sc_task_cancelled())
        pthread_cond_wait(&c->not_empty, &c->mu);
    if (c->len > 0) {
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
        c->head = (c->head + 1u) % c->cap;
        c->len--;
        pthread_cond_signal(&c->not_full);
    } else if (sc_task_cancelled()) {
        rc = SC_CANCELLED;
    } else {
        rc = SC_CLOSED;
    }
    pthread_mutex_unlock(&c->mu);
    return rc;
}

int sc_chan_try_recv(sc_chan_t *c, void *out) {
    int rc;
    pthread_mutex_lock(&c->mu);
    if (c->len > 0) {
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
        c->head = (c->head + 1u) % c->cap;
        c->len--;
        pthread_cond_signal(&c->not_full);
        rc = SC_OK;
    } else {
        rc = c->closed ? SC_CLOSED : SC_BUSY;
    }
    pthread_mutex_unlock(&c->mu);
    return rc;
}

void sc_chan_close(sc_chan_t *c) {
    pthread_mutex_lock(&c->mu);
    c->closed = 1;
    pthread_cond_broadcast(&c->not_empty);
    pthread_cond_broadcast(&c->not_full);
    pthread_mutex_unlock(&c->mu);
}

void sc_chan_free(sc_chan_t *c) {
    if (!c)
        return;
    pthread_cond_destroy(&c->not_empty);
    pthread_cond_destroy(&c->not_full);
    pthread_mutex_destroy(&c->mu);
    free(c->buf);
    free(c);
}

static int chan_try_send(sc_chan_t *c, const void *elem) {
    int rc;
    pthread_mutex_lock(&c->mu);
    if (c->closed) {
        rc = SC_CLOSED;
    } else if (c->len < c->cap) {
        size_t tail = (c->head + c->len) % c->cap;
        memcpy(c->buf + tail * c->elem_size, elem, c->elem_size);
        c->len++;
        pthread_cond_signal(&c->not_empty);
        rc = SC_OK;
    } else {
        rc = SC_BUSY;
    }
    pthread_mutex_unlock(&c->mu);
    return rc;
}

static int select_impl(sc_select_arm *arms, size_t n, uint64_t timeout_ms,
                       int has_timeout, int has_default, int biased) {
    static unsigned g_rr = 0;
    uint64_t deadline = has_timeout ? sc_p_now_ms() + timeout_ms : 0;
    size_t start = (!biased && n > 0) ? ((size_t)(__sync_fetch_and_add(&g_rr, 1u)) % n) : 0;
    size_t k;

    for (;;) {
        if (sc_task_cancelled())
            return SC_SELECT_CANCELLED;
        for (k = 0; k < n; k++) {
            size_t i = (start + k) % n;
            int r = SC_BUSY;
            if (arms[i].kind == SC_ARM_RECV)
                r = sc_chan_try_recv(arms[i].chan, arms[i].buf);
            else if (arms[i].kind == SC_ARM_SEND)
                r = chan_try_send(arms[i].chan, arms[i].buf);
            if (r != SC_BUSY) {
                arms[i].status = r;
                return (int)i;
            }
        }
        if (has_default)
            return SC_SELECT_DEFAULT;
        if (has_timeout && sc_p_now_ms() >= deadline)
            return SC_SELECT_TIMEOUT;
        (void)sc_sleep_ms(1);
    }
}

int sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    return select_impl(arms, n, timeout_ms, has_timeout, has_default, 0);
}

int sc_select_biased(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    return select_impl(arms, n, timeout_ms, has_timeout, has_default, 1);
}
