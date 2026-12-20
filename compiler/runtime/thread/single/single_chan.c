#include "safec_thread.h"
#include "safec_trap.h"
#include "single.h"

#include <stdlib.h>
#include <string.h>

struct sc_chan {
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
    *out = c;
    return SC_OK;
}

int sc_chan_send(sc_chan_t *c, const void *elem) {
    size_t tail;
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    if (c->closed)
        return SC_CLOSED;
    if (c->len == c->cap)
        sc_trap_deadlock("channel send on full channel");
    tail = (c->head + c->len) % c->cap;
    memcpy(c->buf + tail * c->elem_size, elem, c->elem_size);
    c->len++;
    return SC_OK;
}

int sc_chan_recv(sc_chan_t *c, void *out) {
    if (c->len > 0) {
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
        c->head = (c->head + 1u) % c->cap;
        c->len--;
        return SC_OK;
    }
    if (sc_cur && sc_cur->cancelled)
        return SC_CANCELLED;
    if (c->closed)
        return SC_CLOSED;
    sc_trap_deadlock("channel recv on empty channel");
}

int sc_chan_try_recv(sc_chan_t *c, void *out) {
    if (c->len > 0) {
        memcpy(out, c->buf + c->head * c->elem_size, c->elem_size);
        c->head = (c->head + 1u) % c->cap;
        c->len--;
        return SC_OK;
    }
    return c->closed ? SC_CLOSED : SC_BUSY;
}

void sc_chan_close(sc_chan_t *c) {
    if (c)
        c->closed = 1;
}

void sc_chan_free(sc_chan_t *c) {
    if (!c)
        return;
    free(c->buf);
    free(c);
}

int sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    size_t i;
    (void)timeout_ms;

    if (sc_cur && sc_cur->cancelled)
        return SC_SELECT_CANCELLED;
    for (i = 0; i < n; i++) {
        if (arms[i].kind == SC_ARM_RECV) {
            int r = sc_chan_try_recv(arms[i].chan, arms[i].buf);
            if (r != SC_BUSY) {
                arms[i].status = r;
                return (int)i;
            }
        } else if (arms[i].kind == SC_ARM_SEND) {
            sc_chan_t *c = arms[i].chan;
            if (c->closed) {
                arms[i].status = SC_CLOSED;
                return (int)i;
            }
            if (c->len < c->cap) {
                size_t tail = (c->head + c->len) % c->cap;
                memcpy(c->buf + tail * c->elem_size, arms[i].buf, c->elem_size);
                c->len++;
                arms[i].status = SC_OK;
                return (int)i;
            }
        }
    }
    if (has_default)
        return SC_SELECT_DEFAULT;
    if (has_timeout)
        return SC_SELECT_TIMEOUT;
    sc_trap_deadlock("select");
}

int sc_select_biased(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default) {
    return sc_select(arms, n, timeout_ms, has_timeout, has_default);
}
