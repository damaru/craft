#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <time.h>

#include "safec_os.h"

#include "internal.h"

static uint64_t sc_proc_wait_now_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static uint64_t sc_proc_wait_deadline(uint64_t timeout_ms, uint64_t now)
{
    if (timeout_ms > UINT64_MAX - now)
        return UINT64_MAX;
    return now + timeout_ms;
}

int sc_proc_wait(sc_child_t *c, uint64_t timeout_ms, int has_timeout,
                 int cancellable, int *raw, int *signaled)
{
    struct sc_child_impl *im;
    struct sc_wake *w;
    int saved = errno;
    uint64_t deadline = 0;
    int has_deadline = 0;
    int done = 0;
    int rraw = 0;
    int rsig = 0;
    int r;

    sc_proc_reap();
    if (raw != NULL)
        *raw = 0;
    if (signaled != NULL)
        *signaled = 0;
    if (c == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    im = SC_CHILD_IMPL(c);
    if (im->pid <= 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (cancellable && sc_task_cancelled())
        return -SC_E_CANCELLED;

    r = sc_proc_try_wait(c, &done, &rraw, &rsig);
    if (r != SC_OK)
        return r;
    if (done) {
        if (raw != NULL)
            *raw = rraw;
        if (signaled != NULL)
            *signaled = rsig;
        errno = saved;
        return SC_OK;
    }
    if (has_timeout && timeout_ms == 0)
        return -SC_E_TIMEDOUT;
    if (has_timeout) {
        deadline = sc_proc_wait_deadline(timeout_ms, sc_proc_wait_now_ms());
        has_deadline = 1;
    }

    w = sc_wake_get();
    for (;;) {
        uint64_t slice = 0;
        int has_slice = 0;
        int use_pidfd;

        if (cancellable && sc_task_cancelled())
            return -SC_E_CANCELLED;
        r = sc_proc_try_wait(c, &done, &rraw, &rsig);
        if (r != SC_OK)
            return r;
        if (done) {
            if (raw != NULL)
                *raw = rraw;
            if (signaled != NULL)
                *signaled = rsig;
            errno = saved;
            return SC_OK;
        }

        if (has_deadline) {
            uint64_t now = sc_proc_wait_now_ms();

            if (now >= deadline)
                return -SC_E_TIMEDOUT;
            slice = deadline - now;
            has_slice = 1;
        }
        use_pidfd = im->pidfd > 0;
        if (!use_pidfd) {
            uint64_t step = (uint64_t)SC_OS_POLL_INTERVAL_MS;

            if (step == 0)
                step = 1;
            if (!has_slice || slice > step) {
                slice = step;
                has_slice = 1;
            }
        }

        if (use_pidfd)
            r = sc_wake_wait(w, im->pidfd, POLLIN, slice, has_slice,
                             cancellable, NULL);
        else
            r = sc_wake_wait(w, -1, 0, slice, has_slice, cancellable, NULL);
        if (r == SC_OK)
            continue;
        if (r == -SC_E_CANCELLED)
            return r;
        if (r == -SC_E_TIMEDOUT) {
            if (has_deadline && sc_proc_wait_now_ms() >= deadline)
                return -SC_E_TIMEDOUT;
            continue;
        }
        return r;
    }
}
