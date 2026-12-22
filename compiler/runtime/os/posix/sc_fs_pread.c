#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_pread(sc_handle_t h, void *buf, size_t n, uint64_t off,
                size_t *got, int cancellable)
{
    int saved = errno;
    ssize_t r;
    int e;

    (void)cancellable;
    if (got == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *got = 0;
    if (n == 0) {
        errno = saved;
        return SC_OK;
    }
    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    if (off > (uint64_t)INT64_MAX) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    for (;;) {
        r = pread(SC_OS_FD(h), buf, n, (off_t)off);
        if (r < 0 && errno == EINTR)
            continue;
        break;
    }
    if (r < 0) {
        e = errno;
        if (e == ESPIPE || e == EOVERFLOW) {
            if (e == EOVERFLOW)
                errno = EINVAL;
            return (e == ESPIPE) ? -SC_E_UNSUPPORTED : -SC_E_INVAL;
        }
        return sc_errmap(e);
    }
    *got = (size_t)r;
    errno = saved;
    return SC_OK;
}
