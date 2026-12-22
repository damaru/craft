#include <errno.h>
#include <stddef.h>

#include "craft_os.h"
#include <unistd.h>

#include "internal.h"

int sc_fs_close(sc_handle_t h)
{
    int saved = errno;

    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    if (close(SC_OS_FD(h)) != 0) {
        int e = errno;

        return sc_errmap(e);
    }
    errno = saved;
    return SC_OK;
}
