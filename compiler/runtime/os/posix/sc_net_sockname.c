#include "net_internal.h"

int sc_net_sockname(sc_handle_t h, sc_sockaddr *a)
{
    struct sockaddr_storage ss;
    socklen_t slen = (socklen_t)sizeof ss;
    int saved = errno;
    int fd;
    int rc;

    if (a == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    memset(a, 0, sizeof *a);
    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    for (;;) {
        if (getsockname(fd, (struct sockaddr *)&ss, &slen) == 0)
            break;
        if (errno == EINTR)
            continue;
        return net_fail_errno(errno);
    }
    rc = net_addr_from_sa((const struct sockaddr *)&ss, slen, a);
    if (rc == SC_OK)
        errno = saved;
    return rc;
}
