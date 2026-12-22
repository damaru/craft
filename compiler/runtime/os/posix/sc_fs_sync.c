#include <errno.h>
#include <stddef.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_sync(sc_handle_t h, int data_only)
{
    int saved = errno;
    int r;

    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    for (;;) {
#if defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__) || \
    defined(__NetBSD__) || defined(__OpenBSD__) || defined(__DragonFly__)
        if (data_only)
            r = fdatasync(SC_OS_FD(h));
        else
            r = fsync(SC_OS_FD(h));
#else
        (void)data_only;
        r = fsync(SC_OS_FD(h));
#endif
        if (r == 0)
            break;
        if (errno == EINTR)
            continue;
        {
            int e = errno;

            return sc_errmap(e);
        }
    }
    errno = saved;
    return SC_OK;
}
