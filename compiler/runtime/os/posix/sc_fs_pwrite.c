#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_fs_pwrite(sc_handle_t h, const void *buf, size_t n, uint64_t off,
                 size_t *sent, int cancellable)
{
    int saved = errno;
    ssize_t r;
    int e;

    (void)cancellable;
    if (sent == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *sent = 0;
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
        r = pwrite(SC_OS_FD(h), buf, n, (off_t)off);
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
    *sent = (size_t)r;
    errno = saved;
    return SC_OK;
}
