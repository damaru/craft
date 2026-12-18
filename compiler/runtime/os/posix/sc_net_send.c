#include "net_internal.h"

int sc_net_send(sc_handle_t h, const void *buf, size_t n, uint64_t timeout_ms,
                int has_timeout, size_t *sent)
{
    struct net_deadline dl;
    struct sc_wake *w;
    int saved = errno;
    int fd;
    int rc;

    if (sent == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *sent = 0;
    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;
    rc = net_require_peer(fd);
    if (rc != SC_OK)
        return rc;

    net_deadline_init(&dl, timeout_ms, has_timeout);
    w = sc_wake_get();
    for (;;) {
        ssize_t r = send(fd, buf, n, net_send_flags());
        int e;

        if (r >= 0) {
            *sent = (size_t)r;
            errno = saved;
            return SC_OK;
        }
        e = errno;
        if (e == EINTR)
            continue;
        if (e == EAGAIN || e == EWOULDBLOCK) {
            short rev = 0;

            rc = net_wait_ready(w, fd, POLLOUT, &dl, 1, &rev);
            if (rc != SC_OK)
                return rc;
            continue;
        }
#ifdef EDESTADDRREQ
        if (e == EDESTADDRREQ)
            return net_fail_errno(EINVAL);
#endif
        return net_fail_errno(e);
    }
}
