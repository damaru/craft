#include <errno.h>
#include <stdint.h>
#include <string.h>

#include "craft_os.h"

#include "internal.h"

int sc_proc_from_raw(uint32_t pid, sc_child_t *c)
{
    struct sc_child_impl *im;
    int saved = errno;

    if (c == NULL || pid == 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    memset(c->bytes, 0, sizeof c->bytes);
    im = SC_CHILD_IMPL(c);
    im->pid = (long)pid;
    im->pidfd = -1;
    im->reaped = 0;
    errno = saved;
    return SC_OK;
}
