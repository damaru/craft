#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_realpath(const uint8_t *p, size_t n, uint8_t *buf, size_t cap,
                   size_t *need)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    char *resolved;
    size_t len;
    size_t m;
    int saved = errno;
    int r;
    int e;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    resolved = realpath(z, NULL);
    if (resolved == NULL) {
        e = errno;
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
    len = strlen(resolved);
    m = len < cap ? len : cap;
    if (m > 0)
        memcpy(buf, resolved, m);
    if (cap > m)
        buf[m] = 0;
    *need = len;
    free(resolved);
    if (z != stack)
        free(z);
    errno = saved;
    return SC_OK;
}
