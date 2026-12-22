#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

void sc_proc_detach(sc_child_t *c)
{
    struct sc_child_impl *im;
    int saved = errno;

    sc_proc_reap();
    if (c == NULL) {
        errno = saved;
        return;
    }
    im = SC_CHILD_IMPL(c);
    if (im->pid > 0 && !im->reaped)
        sc_proc_track(im->pid);
    if (im->pidfd > 0)
        (void)close(im->pidfd);
    memset(c, 0, sizeof *c);
    errno = saved;
}
