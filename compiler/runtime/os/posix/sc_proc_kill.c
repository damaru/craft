#include <errno.h>
#include <signal.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

int sc_proc_kill(sc_child_t *c, int force)
{
    struct sc_child_impl *im;
    int saved = errno;
    int sig = force ? SIGKILL : SIGTERM;

    sc_proc_reap();
    if (c == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    im = SC_CHILD_IMPL(c);
    if (im->pid <= 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (im->reaped) {
        errno = saved;
        return SC_OK;
    }
    if (kill((pid_t)im->pid, sig) != 0) {
        int e = errno;

        errno = e;
        return sc_errmap(e);
    }
    errno = saved;
    return SC_OK;
}
