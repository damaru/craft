#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

#define SC_DETACHED_INIT 16

static long *sc_detached;
static size_t sc_detached_n;
static size_t sc_detached_cap;

void sc_proc_track(long pid)
{
    size_t cap;
    long *next;

    if (pid <= 0)
        return;
    if (sc_detached_n == sc_detached_cap) {
        cap = sc_detached_cap == 0 ? SC_DETACHED_INIT : sc_detached_cap;
        if (cap > SIZE_MAX / 2)
            return;
        cap *= 2;
        if (cap > SIZE_MAX / sizeof *next)
            return;
        next = (long *)realloc(sc_detached, cap * sizeof *next);
        if (next == NULL)
            return;
        sc_detached = next;
        sc_detached_cap = cap;
    }
    sc_detached[sc_detached_n++] = pid;
}

void sc_proc_reap(void)
{
    size_t i = 0;
    int saved = errno;

    while (i < sc_detached_n) {
        int st;
        pid_t r;

        do {
            r = waitpid((pid_t)sc_detached[i], &st, WNOHANG);
        } while (r < 0 && errno == EINTR);
        if (r == 0) {
            i++;
            continue;
        }
        if (r > 0 || errno == ECHILD || errno == ESRCH) {
            sc_detached[i] = sc_detached[sc_detached_n - 1];
            sc_detached_n--;
            continue;
        }
        i++;
    }
    errno = saved;
}
