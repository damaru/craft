#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_truncate(sc_handle_t h, uint64_t n)
{
    int saved = errno;

    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    if (n > (uint64_t)INT64_MAX) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    for (;;) {
        if (ftruncate(SC_OS_FD(h), (off_t)n) == 0)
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
