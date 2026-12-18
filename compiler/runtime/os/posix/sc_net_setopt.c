#include "net_internal.h"

int sc_net_setopt(sc_handle_t h, int opt, uint64_t v)
{
    int saved = errno;
    int fd;
    int rc;
    int val = v != 0 ? 1 : 0;
    int level;
    int name;

    rc = net_handle_fd(h, &fd);
    if (rc != SC_OK)
        return rc;
    switch (opt) {
    case SC_OPT_NODELAY:
        level = IPPROTO_TCP;
        name = TCP_NODELAY;
        break;
    case SC_OPT_BROADCAST:
        level = SOL_SOCKET;
        name = SO_BROADCAST;
        break;
    default:
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    for (;;) {
        if (setsockopt(fd, level, name, &val, (socklen_t)sizeof val) == 0) {
            errno = saved;
            return SC_OK;
        }
        if (errno == EINTR)
            continue;
        return net_fail_errno(errno);
    }
}
