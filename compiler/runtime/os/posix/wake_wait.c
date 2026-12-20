#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "internal.h"

#define WAKE_STACK_POLLFDS 16

static uint64_t wake_now_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static uint64_t wake_deadline(uint64_t timeout_ms, uint64_t now)
{
    if (timeout_ms > UINT64_MAX - now)
        return UINT64_MAX;
    return now + timeout_ms;
}

static int wake_poll_core(struct sc_wake *w, struct pollfd *fds, size_t n,
                          uint64_t timeout_ms, int has_timeout, int cancellable,
                          size_t *ready)
{
    struct pollfd stack[WAKE_STACK_POLLFDS];
    struct pollfd *p = fds;
    size_t total = n;
    struct sc_wake *wake = cancellable ? w : NULL;
    int allocated = 0;
    int hook_on = 0;
    int result = SC_OK;
    int has_deadline = 0;
    uint64_t deadline_ms = 0;
    int saved_errno = errno;

    if (n > 0 && fds == NULL)
        return -SC_E_INVAL;
    if (cancellable && sc_task_cancelled()) {
        errno = saved_errno;
        return -SC_E_CANCELLED;
    }

    if (has_timeout) {
        deadline_ms = wake_deadline(timeout_ms, wake_now_ms());
        has_deadline = 1;
    }
    if (cancellable) {
        int64_t budget = sc_task_budget_ms();
        if (budget >= 0) {
            uint64_t b = (uint64_t)budget;
            uint64_t now = wake_now_ms();
            uint64_t bd = wake_deadline(b, now);
            if (!has_deadline || bd < deadline_ms) {
                deadline_ms = bd;
                has_deadline = 1;
            }
        }
    }

    if (wake != NULL && wake->fd < 0)
        wake = NULL;
    if (wake != NULL) {
        total = n + 1;
        if (total <= WAKE_STACK_POLLFDS) {
            p = stack;
        } else {
            p = (struct pollfd *)malloc(total * sizeof *p);
            if (p == NULL) {
                wake = NULL;
                total = n;
                p = fds;
            } else {
                allocated = 1;
            }
        }
        if (wake != NULL) {
            if (n > 0)
                memcpy(p, fds, n * sizeof *p);
            p[n].fd = wake->fd;
            p[n].events = POLLIN;
            p[n].revents = 0;
        }
    }

    if (cancellable) {
        if (w != NULL)
            sc_wake_reset(w);
        if (sc_task_on_cancel(sc_wake_signal, w) == SC_CANCELLED) {
            if (allocated)
                free(p);
            errno = saved_errno;
            return -SC_E_CANCELLED;
        }
        hook_on = 1;
    }

    for (;;) {
        uint64_t now;
        uint64_t slice;
        int has_slice;
        int timeout_arg;
        int pr;
        size_t i;
        int found = -1;

        if (cancellable && sc_task_cancelled()) {
            result = -SC_E_CANCELLED;
            break;
        }
        has_slice = has_deadline;
        if (has_deadline) {
            now = wake_now_ms();
            if (now >= deadline_ms)
                slice = 0;             /* poll once at the deadline */
            else
                slice = deadline_ms - now;
        } else {
            slice = 0;
        }
        if (cancellable && wake == NULL) {
            uint64_t step = (uint64_t)SC_OS_POLL_INTERVAL_MS;
            if (step == 0)
                step = 1;
            if (!has_slice || slice > step) {
                slice = step;
                has_slice = 1;
            }
        }
        if (has_slice) {
            if (slice > (uint64_t)INT_MAX)
                timeout_arg = INT_MAX;
            else
                timeout_arg = (int)slice;
        } else {
            timeout_arg = -1;
        }

        for (i = 0; i < total; i++)
            p[i].revents = 0;
        pr = poll(total > 0 ? p : NULL, (nfds_t)total, timeout_arg);
        if (pr < 0) {
            if (errno == EINTR)
                continue;
            result = sc_errmap(errno);
            break;
        }
        if (pr == 0) {
            if (cancellable && sc_task_cancelled()) {
                result = -SC_E_CANCELLED;
                break;
            }
            if (has_deadline && wake_now_ms() >= deadline_ms) {
                result = -SC_E_TIMEDOUT;
                break;
            }
            continue;
        }
        if (p != fds && n > 0)
            memcpy(fds, p, n * sizeof *p);
        if (wake != NULL && p[n].revents != 0) {
            result = -SC_E_CANCELLED;
            break;
        }
        for (i = 0; i < n; i++) {
            if (fds[i].revents != 0) {
                found = (int)i;
                break;
            }
        }
        if (found >= 0) {
            if (cancellable && sc_task_cancelled()) {
                result = -SC_E_CANCELLED;
                break;
            }
            if (ready != NULL)
                *ready = (size_t)found;
            result = SC_OK;
            break;
        }
    }

    if (hook_on)
        sc_task_off_cancel();
    if (allocated)
        free(p);
    errno = saved_errno;
    return result;
}

int sc_wake_wait(struct sc_wake *w, int fd, short events,
                 uint64_t timeout_ms, int has_timeout, int cancellable,
                 short *revents)
{
    struct pollfd pfd;
    size_t ready = 0;
    int r;

    if (revents != NULL)
        *revents = 0;
    if (fd < 0)
        return wake_poll_core(w, NULL, 0, timeout_ms, has_timeout,
                              cancellable, NULL);
    pfd.fd = fd;
    pfd.events = events;
    pfd.revents = 0;
    r = wake_poll_core(w, &pfd, 1, timeout_ms, has_timeout, cancellable, &ready);
    if (r == SC_OK && revents != NULL)
        *revents = pfd.revents;
    return r;
}

int sc_wake_poll(struct sc_wake *w, struct pollfd *fds, size_t n,
                 uint64_t timeout_ms, int has_timeout, int cancellable,
                 size_t *ready)
{
    return wake_poll_core(w, fds, n, timeout_ms, has_timeout, cancellable, ready);
}
