#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_fs_symlink(const uint8_t *target, size_t target_n, const uint8_t *lnk,
                  size_t lnk_n)
{
    char stack1[SC_PATHZ_STACK];
    char stack2[SC_PATHZ_STACK];
    char *z1 = NULL;
    char *z2 = NULL;
    int saved = errno;
    int r;
    int e;

    r = sc_pathz(target, target_n, stack1, sizeof stack1, &z1);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    r = sc_pathz(lnk, lnk_n, stack2, sizeof stack2, &z2);
    if (r != SC_OK) {
        if (z1 != stack1)
            free(z1);
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    if (symlink(z1, z2) != 0) {
        e = errno;
        if (z1 != stack1)
            free(z1);
        if (z2 != stack2)
            free(z2);
        errno = e;
        return sc_errmap(e);
    }
    if (z1 != stack1)
        free(z1);
    if (z2 != stack2)
        free(z2);
    errno = saved;
    return SC_OK;
}
