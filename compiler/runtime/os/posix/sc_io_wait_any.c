#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>

#include "safec_os.h"

#include "internal.h"

#define SC_IO_WAIT_STACK 16

int sc_io_wait_any(const sc_handle_t *hs, size_t n, uint64_t timeout_ms,
                   int has_timeout, size_t *ready)
{
    struct pollfd stack[SC_IO_WAIT_STACK];
    struct pollfd *fds = stack;
    int allocated = 0;
    size_t i;
    size_t idx = 0;
    int saved = errno;
    int r;

    if (n > 0 && hs == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (n > SC_IO_WAIT_STACK) {
        if (n > SIZE_MAX / sizeof *fds) {
            errno = ENOMEM;
            return -SC_E_NOMEM;
        }
        fds = (struct pollfd *)malloc(n * sizeof *fds);
        if (fds == NULL) {
            errno = ENOMEM;
            return -SC_E_NOMEM;
        }
        allocated = 1;
    }
    for (i = 0; i < n; i++) {
        sc_handle_t h = hs[i];

        if (h < 0 || h > INT_MAX) {
            if (allocated)
                free(fds);
            errno = EINVAL;
            return -SC_E_INVAL;
        }
        fds[i].fd = (int)h;
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }

    if (has_timeout && timeout_ms == 0) {
        int pr;

        if (sc_task_cancelled()) {
            if (allocated)
                free(fds);
            return -SC_E_CANCELLED;
        }
        do {
            pr = poll(n > 0 ? fds : NULL, (nfds_t)n, 0);
        } while (pr < 0 && errno == EINTR);
        if (pr < 0) {
            int e = errno;

            if (allocated)
                free(fds);
            errno = e;
            return sc_errmap(e);
        }
        if (pr == 0) {
            if (allocated)
                free(fds);
            return -SC_E_TIMEDOUT;
        }
        for (i = 0; i < n; i++) {
            if (fds[i].revents != 0) {
                if (ready != NULL)
                    *ready = i;
                if (allocated)
                    free(fds);
                errno = saved;
                return SC_OK;
            }
        }
        if (allocated)
            free(fds);
        return -SC_E_TIMEDOUT;
    }

    r = sc_wake_poll(sc_wake_get(), fds, n, timeout_ms, has_timeout, 1, &idx);
    if (r == SC_OK) {
        if (ready != NULL)
            *ready = idx;
        errno = saved;
    }
    if (allocated)
        free(fds);
    return r;
}
