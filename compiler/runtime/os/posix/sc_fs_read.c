#include <errno.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

static int fs_read_is_regular(int fd)
{
    struct stat st;

    return fstat(fd, &st) == 0 && S_ISREG(st.st_mode);
}

int sc_fs_read(sc_handle_t h, void *buf, size_t n, size_t *got,
               int cancellable)
{
    int fd = SC_OS_FD(h);
    int saved = errno;
    ssize_t r;
    struct sc_wake *w;

    if (got == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *got = 0;
    if (cancellable && sc_task_cancelled()) {
        errno = saved;
        return -SC_E_CANCELLED;
    }
    if (n == 0) {
        errno = saved;
        return SC_OK;
    }
    if (h < 0) {
        errno = EBADF;
        return sc_errmap(EBADF);
    }
    if (!cancellable || fs_read_is_regular(fd)) {
        for (;;) {
            r = read(fd, buf, n);
            if (r < 0 && errno == EINTR)
                continue;
            break;
        }
        if (r < 0) {
            int e = errno;

            if (e == ESPIPE)
                return -SC_E_UNSUPPORTED;
            return sc_errmap(e);
        }
        *got = (size_t)r;
        errno = saved;
        return SC_OK;
    }

    w = sc_wake_get();
    for (;;) {
        short revents = 0;
        int wr;

        if (sc_task_cancelled()) {
            errno = saved;
            return -SC_E_CANCELLED;
        }
        wr = sc_wake_wait(w, fd, POLLIN, 0, 0, 1, &revents);
        if (wr == -SC_E_CANCELLED) {
            errno = saved;
            return -SC_E_CANCELLED;
        }
        if (wr == -SC_E_TIMEDOUT) {
            if (sc_task_cancelled()) {
                errno = saved;
                return -SC_E_CANCELLED;
            }
            continue;
        }
        if (wr != SC_OK)
            return wr;
        for (;;) {
            r = read(fd, buf, n);
            if (r < 0 && errno == EINTR)
                continue;
            break;
        }
        if (r >= 0) {
            *got = (size_t)r;
            errno = saved;
            return SC_OK;
        }
        if (errno == EAGAIN
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
            || errno == EWOULDBLOCK
#endif
        ) {
            continue;
        }
        if (errno == ESPIPE)
            return -SC_E_UNSUPPORTED;
        return sc_errmap(errno);
    }
}
