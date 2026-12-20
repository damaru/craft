#define _POSIX_C_SOURCE 200809L

#include "include/safec_poll.h"

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stdlib.h>
#if defined(SC_POLL_WAKE) || defined(SC_POLL_FALLBACK)
#include "internal.h"
#endif

/* Cancellable OS-handle readiness polling (proposal
   concurrency-io-readiness-and-deadlines).  This native-slice implementation
   maps sc_poll_fd entries onto POSIX poll(2); the full binding backends add
   the task wake object and deadline cancellation. */
int sc_poll_wait(sc_poll_fd *fds, size_t nfds, uint64_t timeout_ms)
{
    struct pollfd *p = NULL;
    size_t i;
#if !defined(SC_POLL_WAKE) && !defined(SC_POLL_FALLBACK)
    int timeout;
#endif
    int rc;

    if (nfds > 0 && !fds)
        return -1;
    if (nfds > (size_t)INT_MAX)
        return -1;
    if (nfds > 0) {
        p = (struct pollfd *)calloc(nfds, sizeof *p);
        if (!p)
            return -1;
    }
    for (i = 0; i < nfds; i++) {
        p[i].fd = (fds[i].handle >= 0 && fds[i].handle <= INT_MAX)
                      ? (int)fds[i].handle : -1;
        p[i].events = 0;
        if (fds[i].events & SC_POLL_IN)
            p[i].events |= POLLIN;
        if (fds[i].events & SC_POLL_OUT)
            p[i].events |= POLLOUT;
        if (fds[i].events & SC_POLL_ERR)
            p[i].events |= POLLERR;
        if (fds[i].events & SC_POLL_HUP)
            p[i].events |= POLLHUP;
        p[i].revents = 0;
    }
#ifdef SC_POLL_WAKE
    {
        int has_timeout = timeout_ms != (uint64_t)-1;
        size_t ready = 0;
        int r;

        if (!has_timeout)
            timeout_ms = 0;
        r = sc_wake_poll(sc_wake_get(), p, nfds, timeout_ms, has_timeout, 1,
                         &ready);
        if (r == -SC_E_CANCELLED) {
            free(p);
            return -SC_E_CANCELLED;
        }
        if (r == -SC_E_TIMEDOUT) {
            rc = 0;
        } else if (r != SC_OK) {
            free(p);
            return r < 0 ? r : -1;
        } else {
            rc = 0;
            for (i = 0; i < nfds; i++)
                if (p[i].revents != 0)
                    rc++;
        }
    }
#elif defined(SC_POLL_FALLBACK)
    {
        int has_timeout = timeout_ms != (uint64_t)-1;
        uint64_t remaining = timeout_ms;

        for (;;) {
            int slice = (int)SC_OS_POLL_INTERVAL_MS;

            if (slice <= 0)
                slice = 1;
            if (sc_task_cancelled()) {
                free(p);
                return -SC_E_CANCELLED;
            }
            if (has_timeout && remaining == 0) {
                rc = 0;
                break;
            }
            if (has_timeout && remaining < (uint64_t)slice)
                slice = (int)remaining;
            rc = poll(p, (nfds_t)nfds, slice);
            if (rc < 0) {
                if (errno == EINTR)
                    continue;
                free(p);
                return -1;
            }
            if (rc > 0)
                break;
            if (has_timeout) {
                if (remaining <= (uint64_t)slice) {
                    rc = 0;
                    break;
                }
                remaining -= (uint64_t)slice;
            }
        }
    }
#else
    if (timeout_ms == (uint64_t)-1) {
        timeout = -1;
    } else {
        timeout = timeout_ms > (uint64_t)INT_MAX ? INT_MAX : (int)timeout_ms;
    }
    rc = poll(p, (nfds_t)nfds, timeout);
#endif
    if (rc >= 0) {
        for (i = 0; i < nfds; i++) {
            uint32_t re = 0;

            if (p[i].revents & POLLIN)
                re |= SC_POLL_IN;
            if (p[i].revents & POLLOUT)
                re |= SC_POLL_OUT;
            if (p[i].revents & POLLERR)
                re |= SC_POLL_ERR;
            if (p[i].revents & POLLHUP)
                re |= SC_POLL_HUP;
            if (p[i].revents & POLLNVAL)
                re |= SC_POLL_ERR;
            fds[i].revents = re;
        }
    }
    free(p);
    return rc;
}
