#include "net_internal.h"

int sc_net_sendto(sc_handle_t h, const void *buf, size_t n,
                  const sc_sockaddr *to, size_t *sent)
{
    struct sockaddr_storage ss;
    struct sc_wake *w;
    socklen_t slen;
    int saved = errno;
    int fd;
    int rc;

    if (to == NULL || sent == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *sent = 0;
    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    rc = net_sa_from_addr(to, &ss, &slen);
    if (rc != SC_OK)
        return rc;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;

    w = sc_wake_get();
    for (;;) {
        ssize_t r = sendto(fd, buf, n, net_send_flags(),
                           (const struct sockaddr *)&ss, slen);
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

            rc = net_wait_ready(w, fd, POLLOUT, NULL, 1, &rev);
            if (rc != SC_OK)
                return rc;
            continue;
        }
#ifdef EMSGSIZE
        if (e == EMSGSIZE)
            return net_fail_errno(EINVAL);
#endif
        return net_fail_errno(e);
    }
}
