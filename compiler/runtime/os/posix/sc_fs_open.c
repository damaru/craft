#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_open(const uint8_t *p, size_t n, unsigned flags, unsigned mode,
               sc_handle_t *h)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    int oflags;
    int fd;
    int r;
    int saved = errno;
    int e;
    mode_t m;

    if (h == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if ((flags & (SC_O_READ | SC_O_WRITE | SC_O_APPEND)) == 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if ((flags & ~(SC_O_READ | SC_O_WRITE | SC_O_APPEND | SC_O_TRUNC |
                   SC_O_CREATE | SC_O_EXCL)) != 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }

    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }

    if ((flags & SC_O_READ) != 0 && (flags & (SC_O_WRITE | SC_O_APPEND)) != 0)
        oflags = O_RDWR;
    else if ((flags & (SC_O_WRITE | SC_O_APPEND)) != 0)
        oflags = O_WRONLY;
    else
        oflags = O_RDONLY;
    if ((flags & SC_O_APPEND) != 0)
        oflags |= O_APPEND;
    if ((flags & SC_O_TRUNC) != 0)
        oflags |= O_TRUNC;
    if ((flags & SC_O_CREATE) != 0)
        oflags |= O_CREAT;
    if ((flags & SC_O_EXCL) != 0)
        oflags |= O_EXCL;
#ifdef O_CLOEXEC
    oflags |= O_CLOEXEC;
#endif

    m = (mode_t)mode;
    if ((flags & SC_O_CREATE) != 0 && m == 0)
        m = 0666;

    fd = open(z, oflags, m);
    if (fd < 0) {
        e = errno;
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
#ifndef O_CLOEXEC
    {
        int fl = fcntl(fd, F_GETFD, 0);

        if (fl < 0 || fcntl(fd, F_SETFD, fl | FD_CLOEXEC) < 0) {
            e = errno;
            (void)close(fd);
            if (z != stack)
                free(z);
            errno = e;
            return sc_errmap(e);
        }
    }
#endif
    if (z != stack)
        free(z);
    *h = SC_OS_HANDLE(fd);
    errno = saved;
    return SC_OK;
}
