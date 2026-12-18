#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_fs_remove_file(const uint8_t *p, size_t n)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    int saved = errno;
    int r;
    int e;

    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    if (unlink(z) != 0) {
        e = errno;
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
    if (z != stack)
        free(z);
    errno = saved;
    return SC_OK;
}
