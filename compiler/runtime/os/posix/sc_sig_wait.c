#include <stdint.h>
#include <time.h>

#include "internal.h"

static uint64_t sc_sig_now_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

int sc_sig_wait(int id, uint64_t timeout_ms, int has_timeout)
{
    struct sc_wake *w;
    uint64_t deadline_ms = 0;
    int has_deadline = 0;
    int fd;
    int v;

    if (id < 0 || id >= SC_SIG_MAX)
        return -SC_E_INVAL;
    if (!sc_sig_tab_is_used(id))
        return -SC_E_INVAL;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;
    v = sc_sig_tab_take(id);
    if (v >= 0)
        return v;
    if (has_timeout) {
        uint64_t now;
        if (timeout_ms == 0)
            return -SC_E_TIMEDOUT;
        now = sc_sig_now_ms();
        if (timeout_ms > UINT64_MAX - now)
            deadline_ms = UINT64_MAX;
        else
            deadline_ms = now + timeout_ms;
        has_deadline = 1;
    }
    fd = sc_sig_tab_wait_fd();
    w = sc_wake_get();

    for (;;) {
        struct pollfd pfd;
        struct pollfd *pfds = NULL;
        size_t npfds = 0;
        size_t ready = 0;
        uint64_t slice = 0;
        int has_slice = 0;
        int r;

        if (sc_task_cancelled())
            return -SC_E_CANCELLED;
        v = sc_sig_tab_take(id);
        if (v >= 0)
            return v;

        if (has_deadline) {
            uint64_t now = sc_sig_now_ms();
            if (now >= deadline_ms)
                return -SC_E_TIMEDOUT;
            slice = deadline_ms - now;
            has_slice = 1;
        }
        if (fd >= 0) {
            pfd.fd = fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            pfds = &pfd;
            npfds = 1;
        } else {
            uint64_t step = (uint64_t)SC_OS_POLL_INTERVAL_MS;
            if (step == 0)
                step = 1;
            if (!has_slice || slice > step)
                slice = step;
            has_slice = 1;
        }
        r = sc_wake_poll(w, pfds, npfds, slice, has_slice, 1, &ready);
        if (r == -SC_E_CANCELLED)
            return -SC_E_CANCELLED;
        if (r == SC_OK) {
            if (fd >= 0)
                sc_sig_tab_drain();
            continue;
        }
        if (r == -SC_E_TIMEDOUT) {
            if (has_deadline && sc_sig_now_ms() >= deadline_ms)
                return -SC_E_TIMEDOUT;
            continue;
        }
        return r;
    }
}
