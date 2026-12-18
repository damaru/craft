#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/eventfd.h>
#endif

#include "internal.h"

static int wake_fd_setup(int fd)
{
    int fl = fcntl(fd, F_GETFL, 0);
    int fdfl = fcntl(fd, F_GETFD, 0);

    if (fl < 0 || fdfl < 0)
        return -1;
    if (fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0)
        return -1;
    if (fcntl(fd, F_SETFD, fdfl | FD_CLOEXEC) < 0)
        return -1;
    return 0;
}

static void wake_make_pipe(struct sc_wake *w)
{
    int p[2];

    if (pipe(p) != 0)
        return;
    if (wake_fd_setup(p[0]) != 0 || wake_fd_setup(p[1]) != 0) {
        (void)close(p[0]);
        (void)close(p[1]);
        return;
    }
    w->fd = p[0];
    w->wfd = p[1];
}

struct sc_wake *sc_wake_get(void)
{
    void **slot = sc_task_slot();
    struct sc_wake *w;

    if (slot == NULL)
        return NULL;
    w = (struct sc_wake *)*slot;
    if (w != NULL)
        return w;

    w = (struct sc_wake *)calloc(1, sizeof *w);
    if (w == NULL)
        return NULL;
    w->fd = -1;
    w->wfd = -1;
#if defined(__linux__)
    w->fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
#endif
    if (w->fd < 0)
        wake_make_pipe(w);
    if (w->fd < 0) {
        free(w);
        return NULL;
    }

    *slot = w;
    sc_task_slot_dtor(sc_wake_destroy);
    return w;
}

void sc_wake_signal(void *arg)
{
    struct sc_wake *w = (struct sc_wake *)arg;
    int saved = errno;

    if (w == NULL)
        return;
    if (w->wfd >= 0) {
        char byte = 1;
        ssize_t r = write(w->wfd, &byte, 1);
        (void)r;
    } else if (w->fd >= 0) {
        uint64_t one = 1;
        ssize_t r = write(w->fd, &one, sizeof one);
        (void)r;
    }
    errno = saved;
}

void sc_wake_reset(struct sc_wake *w)
{
    int saved = errno;

    if (w == NULL || w->fd < 0) {
        errno = saved;
        return;
    }
    if (w->wfd < 0) {
        uint64_t v;
        for (;;) {
            ssize_t r = read(w->fd, &v, sizeof v);
            if (r < 0 && errno == EINTR)
                continue;
            break;
        }
    } else {
        char buf[64];
        for (;;) {
            ssize_t r = read(w->fd, buf, sizeof buf);
            if (r > 0)
                continue;
            if (r < 0 && errno == EINTR)
                continue;
            break;
        }
    }
    errno = saved;
}

void sc_wake_destroy(void *arg)
{
    struct sc_wake *w = (struct sc_wake *)arg;
    void **slot;

    if (w == NULL)
        return;
    slot = sc_task_slot();
    if (slot != NULL && *slot == arg)
        *slot = NULL;
    if (w->fd >= 0)
        (void)close(w->fd);
    if (w->wfd >= 0)
        (void)close(w->wfd);
    free(w);
}
