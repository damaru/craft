#include "net_internal.h"

int sc_net_connect_udp(sc_handle_t h, const sc_sockaddr *a)
{
    struct sockaddr_storage ss;
    socklen_t slen;
    int saved = errno;
    int fd;
    int rc;
    int e;

    if (a == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    rc = net_sa_from_addr(a, &ss, &slen);
    if (rc != SC_OK)
        return rc;

    rc = SC_OK;
    for (;;) {
        if (connect(fd, (const struct sockaddr *)&ss, slen) == 0) {
            errno = saved;
            return SC_OK;
        }
        e = errno;
        if (e == EINTR)
            continue;
        if (e == EINPROGRESS || e == EALREADY || e == EAGAIN ||
            e == EWOULDBLOCK) {
            short rev = 0;
            int soerr = 0;
            socklen_t soerr_len = (socklen_t)sizeof soerr;

            rc = net_wait_ready(NULL, fd, POLLOUT, NULL, 0, &rev);
            if (rc != SC_OK)
                return rc;
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &soerr, &soerr_len) != 0)
                return net_fail_errno(errno);
            if (soerr == 0) {
                errno = saved;
                return SC_OK;
            }
            if (soerr == EINPROGRESS || soerr == EALREADY ||
                soerr == EAGAIN || soerr == EWOULDBLOCK)
                continue;
            return net_fail_errno(soerr);
        }
        return net_fail_errno(e);
    }
}
