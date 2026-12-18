#include <errno.h>
#include <stdint.h>
#include <time.h>

#include "internal.h"

/* C99 has no portable sub-second sleep.  The stdc profile polls in
   poll_interval_ms slices (bindings.md section 3.4) and spends a slice in a
   bounded clock() spin so cancellation and timeouts still advance. */
static uint64_t sc_stdc_now_ms(void)
{
    clock_t c = clock();

    if (c == (clock_t)-1)
        return 0;
    return (uint64_t)c * 1000u / (uint64_t)CLOCKS_PER_SEC;
}

static void sc_stdc_spin_ms(uint64_t ms)
{
    clock_t start = clock();
    uint64_t want;

    if (start == (clock_t)-1 || ms == 0)
        return;
    want = ms * (uint64_t)CLOCKS_PER_SEC;
    for (;;) {
        clock_t now = clock();

        if (now == (clock_t)-1 || now < start)
            return;
        if ((uint64_t)(now - start) * 1000u >= want)
            return;
    }
}

int sc_sig_wait(int id, uint64_t timeout_ms, int has_timeout)
{
    uint64_t deadline = 0;
    int saved = errno;
    int v;

    if (id < 0 || id >= SC_STDC_SIG_MAX)
        return -SC_E_INVAL;
    if (!sc_stdc_sig_watch_tab[id].used)
        return -SC_E_INVAL;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;
    v = sc_sig_take(id);
    if (v >= 0) {
        errno = saved;
        return v;
    }
    if (has_timeout) {
        uint64_t now;

        if (timeout_ms == 0)
            return -SC_E_TIMEDOUT;
        now = sc_stdc_now_ms();
        if (timeout_ms > UINT64_MAX - now)
            deadline = UINT64_MAX;
        else
            deadline = now + timeout_ms;
    }
    for (;;) {
        uint64_t slice = (uint64_t)SC_OS_POLL_INTERVAL_MS;

        if (slice == 0)
            slice = 1;
        if (sc_task_cancelled())
            return -SC_E_CANCELLED;
        v = sc_sig_take(id);
        if (v >= 0) {
            errno = saved;
            return v;
        }
        if (has_timeout) {
            uint64_t now = sc_stdc_now_ms();

            if (now >= deadline)
                return -SC_E_TIMEDOUT;
            if (deadline - now < slice)
                slice = deadline - now;
        }
        sc_stdc_spin_ms(slice);
    }
}
