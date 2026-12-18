#include "net_internal.h"

int sc_net_connect(const sc_sockaddr *a, uint64_t timeout_ms, int has_timeout,
                   sc_handle_t *out)
{
    struct sockaddr_storage ss;
    struct net_deadline dl;
    struct sc_wake *w;
    socklen_t slen;
    int saved = errno;
    int domain;
    int fd;
    int rc;
    int e;

    if (a == NULL || out == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *out = SC_OS_BAD_HANDLE;
    rc = net_domain(a->family, &domain);
    if (rc != SC_OK)
        return rc;
    rc = net_sa_from_addr(a, &ss, &slen);
    if (rc != SC_OK)
        return rc;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;

    fd = net_socket_open(domain, SOCK_STREAM, 0);
    if (fd < 0)
        return net_fail_errno(errno);
    for (;;) {
        if (connect(fd, (const struct sockaddr *)&ss, slen) == 0) {
            *out = SC_OS_HANDLE(fd);
            errno = saved;
            return SC_OK;
        }
        if (errno == EINTR)
            continue;
        break;
    }
    e = errno;
    if (e != EINPROGRESS && e != EALREADY && e != EAGAIN &&
        e != EWOULDBLOCK) {
        (void)close(fd);
        return net_fail_errno(e);
    }

    net_deadline_init(&dl, timeout_ms, has_timeout);
    w = sc_wake_get();
    for (;;) {
        short rev = 0;
        int soerr = 0;
        socklen_t soerr_len = (socklen_t)sizeof soerr;

        rc = net_wait_ready(w, fd, POLLOUT, &dl, 1, &rev);
        if (rc != SC_OK) {
            (void)close(fd);
            return rc;
        }
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &soerr, &soerr_len) != 0) {
            e = errno;
            (void)close(fd);
            return net_fail_errno(e);
        }
        if (soerr == 0) {
            *out = SC_OS_HANDLE(fd);
            errno = saved;
            return SC_OK;
        }
        if (soerr == EINPROGRESS || soerr == EALREADY || soerr == EINTR ||
            soerr == EAGAIN || soerr == EWOULDBLOCK)
            continue;
        (void)close(fd);
        return net_fail_errno(soerr);
    }
}
