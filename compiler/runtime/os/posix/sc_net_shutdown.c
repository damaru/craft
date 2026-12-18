#include "net_internal.h"

int sc_net_shutdown(sc_handle_t h, int how)
{
    int fd;
    int rc;
    int saved = errno;
    int posix_how;

    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    switch (how) {
    case 0:
        posix_how = SHUT_RD;
        break;
    case 1:
        posix_how = SHUT_WR;
        break;
    case 2:
        posix_how = SHUT_RDWR;
        break;
    default:
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    for (;;) {
        if (shutdown(fd, posix_how) == 0) {
            errno = saved;
            return SC_OK;
        }
        if (errno == EINTR)
            continue;
        return net_fail_errno(errno);
    }
}
