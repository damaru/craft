#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_proc_try_wait(sc_child_t *c, int *done, int *raw, int *signaled)
{
    struct sc_child_impl *im;
    int saved = errno;
    int st;
    pid_t r;

    sc_proc_reap();
    if (done != NULL)
        *done = 0;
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
    if (im->reaped) {
        if (done != NULL)
            *done = 1;
        if (raw != NULL)
            *raw = im->raw;
        if (signaled != NULL)
            *signaled = im->signaled;
        errno = saved;
        return SC_OK;
    }

    do {
        r = waitpid((pid_t)im->pid, &st, WNOHANG);
    } while (r < 0 && errno == EINTR);
    if (r == 0) {
        errno = saved;
        return SC_OK;
    }
    if (r < 0) {
        int e = errno;

        errno = e;
        return sc_errmap(e);
    }

    if (WIFEXITED(st)) {
        im->exited = 1;
        im->raw = WEXITSTATUS(st);
        im->signaled = 0;
    } else if (WIFSIGNALED(st)) {
        im->exited = 0;
        im->raw = WTERMSIG(st);
        im->signaled = 1;
    } else {
        im->exited = 1;
        im->raw = 0;
        im->signaled = 0;
    }
    im->reaped = 1;
    if (im->pidfd > 0) {
        (void)close(im->pidfd);
        im->pidfd = -1;
    }
    if (done != NULL)
        *done = 1;
    if (raw != NULL)
        *raw = im->raw;
    if (signaled != NULL)
        *signaled = im->signaled;
    errno = saved;
    return SC_OK;
}
