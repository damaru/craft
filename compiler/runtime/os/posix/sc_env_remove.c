#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

int sc_env_remove(const uint8_t *k, size_t kn)
{
    char kstack[SC_PATHZ_STACK];
    char *kz = NULL;
    int r;
    int e;

    if (k == NULL || kn == 0 || memchr(k, '=', kn) != NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    r = sc_pathz(k, kn, kstack, sizeof kstack, &kz);
    if (r != SC_OK) {
        errno = (r == -SC_E_INVAL) ? EINVAL : ENOMEM;
        return r;
    }
    if (unsetenv(kz) != 0) {
        e = errno;
        if (kz != kstack)
            free(kz);
        errno = e;
        return sc_errmap(e);
    }
    if (kz != kstack)
        free(kz);
    return SC_OK;
}
