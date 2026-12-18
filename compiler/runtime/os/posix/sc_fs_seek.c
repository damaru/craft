#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_fs_seek(sc_handle_t h, int whence, int64_t off, uint64_t *pos)
{
    int saved = errno;
    int w;
    off_t r;

    if (pos == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    switch (whence) {
    case SEEK_SET:
        w = SEEK_SET;
        break;
    case SEEK_CUR:
        w = SEEK_CUR;
        break;
    case SEEK_END:
        w = SEEK_END;
        break;
    default:
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    for (;;) {
        r = lseek(SC_OS_FD(h), (off_t)off, w);
        if (r == (off_t)-1 && errno == EINTR)
            continue;
        break;
    }
    if (r == (off_t)-1) {
        int e = errno;

        if (e == ESPIPE)
            return -SC_E_UNSUPPORTED;
        if (e == EOVERFLOW)
            return -SC_E_INVAL;
        return sc_errmap(e);
    }
    if (r < 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *pos = (uint64_t)r;
    errno = saved;
    return SC_OK;
}
