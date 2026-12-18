#include "net_internal.h"

int sc_net_listen(const sc_sockaddr *a, unsigned backlog, sc_handle_t *h,
                  sc_sockaddr *bound)
{
    struct sockaddr_storage ss;
    socklen_t slen;
    socklen_t blen;
    int saved = errno;
    int fd;
    int domain;
    int rc;
    int e;
    int bl;

    if (a == NULL || h == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *h = SC_OS_BAD_HANDLE;
    if (bound != NULL)
        memset(bound, 0, sizeof *bound);
    rc = net_domain(a->family, &domain);
    if (rc != SC_OK)
        return rc;
    rc = net_sa_from_addr(a, &ss, &slen);
    if (rc != SC_OK)
        return rc;

    fd = net_socket_open(domain, SOCK_STREAM, 0);
    if (fd < 0)
        return net_fail_errno(errno);
    if (a->family == SC_AF_INET6 && net_set_v6only(fd) != 0) {
        e = errno;
        (void)close(fd);
        return net_fail_errno(e);
    }
    if (net_set_reuseaddr(fd) != 0) {
        e = errno;
        (void)close(fd);
        return net_fail_errno(e);
    }
    for (;;) {
        if (bind(fd, (const struct sockaddr *)&ss, slen) == 0)
            break;
        if (errno == EINTR)
            continue;
        e = errno;
        (void)close(fd);
        return net_fail_errno(e);
    }
    bl = backlog > (unsigned)INT_MAX ? INT_MAX : (int)backlog;
    for (;;) {
        if (listen(fd, bl) == 0)
            break;
        if (errno == EINTR)
            continue;
        e = errno;
        (void)close(fd);
        return net_fail_errno(e);
    }
    if (bound != NULL) {
        blen = (socklen_t)sizeof ss;
        for (;;) {
            if (getsockname(fd, (struct sockaddr *)&ss, &blen) == 0)
                break;
            if (errno == EINTR)
                continue;
            e = errno;
            (void)close(fd);
            return net_fail_errno(e);
        }
        rc = net_addr_from_sa((const struct sockaddr *)&ss, blen, bound);
        if (rc != SC_OK) {
            (void)close(fd);
            return rc;
        }
    }
    *h = SC_OS_HANDLE(fd);
    errno = saved;
    return SC_OK;
}
