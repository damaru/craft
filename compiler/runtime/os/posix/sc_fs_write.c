#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

static int fs_write_is_regular(int fd)
{
    struct stat st;

    return fstat(fd, &st) == 0 && S_ISREG(st.st_mode);
}

static ssize_t fs_write_call(int fd, const void *buf, size_t n)
{
#ifdef SIGPIPE
    sigset_t set;
    sigset_t old;
    int newly_blocked = 0;
    ssize_t r;

    sigemptyset(&set);
    sigaddset(&set, SIGPIPE);
    if (sigprocmask(SIG_BLOCK, &set, &old) == 0) {
        if (sigismember(&old, SIGPIPE) == 0)
            newly_blocked = 1;
    }
    r = write(fd, buf, n);
    if (newly_blocked) {
        int e = errno;

        if (r < 0 && e == EPIPE) {
            struct timespec zero;

            zero.tv_sec = 0;
            zero.tv_nsec = 0;
            while (sigtimedwait(&set, NULL, &zero) < 0 && errno == EINTR)
                ;
        }
        (void)sigprocmask(SIG_SETMASK, &old, NULL);
        errno = e;
    }
    return r;
#else
    return write(fd, buf, n);
#endif
}

int sc_fs_write(sc_handle_t h, const void *buf, size_t n, size_t *sent,
                int cancellable)
{
    int fd = SC_OS_FD(h);
    int saved = errno;
    ssize_t r;
    struct sc_wake *w;

    if (sent == NULL || (buf == NULL && n > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *sent = 0;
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
    if (!cancellable || fs_write_is_regular(fd)) {
        for (;;) {
            r = fs_write_call(fd, buf, n);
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
        *sent = (size_t)r;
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
        wr = sc_wake_wait(w, fd, POLLOUT, 0, 0, 1, &revents);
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
            r = fs_write_call(fd, buf, n);
            if (r < 0 && errno == EINTR)
                continue;
            break;
        }
        if (r >= 0) {
            *sent = (size_t)r;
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
