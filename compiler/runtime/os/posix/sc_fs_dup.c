#include <errno.h>
#include <fcntl.h>
#include <stddef.h>

#include "safec_os.h"

#include "internal.h"

int sc_fs_dup(sc_handle_t h, sc_handle_t *out)
{
    int saved = errno;
    int fd;

    if (out == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
#ifdef F_DUPFD_CLOEXEC
    fd = fcntl(SC_OS_FD(h), F_DUPFD_CLOEXEC, 0);
#else
    fd = fcntl(SC_OS_FD(h), F_DUPFD, 0);
    if (fd >= 0) {
        int fl = fcntl(fd, F_GETFD, 0);

        if (fl >= 0)
            (void)fcntl(fd, F_SETFD, fl | FD_CLOEXEC);
    }
#endif
    if (fd < 0) {
        int e = errno;

        return sc_errmap(e);
    }
    *out = SC_OS_HANDLE(fd);
    errno = saved;
    return SC_OK;
}
