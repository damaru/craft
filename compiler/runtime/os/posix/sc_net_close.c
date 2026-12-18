#include "net_internal.h"

int sc_net_close(sc_handle_t h)
{
    int saved = errno;
    int fd;
    int rc;

    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    if (close(fd) == 0) {
        errno = saved;
        return SC_OK;
    }
    return net_fail_errno(errno);
}
