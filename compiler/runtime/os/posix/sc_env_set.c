#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

int sc_env_set(const uint8_t *k, size_t kn, const uint8_t *v, size_t vn)
{
    char kstack[SC_PATHZ_STACK];
    char vstack[SC_PATHZ_STACK];
    char *kz = NULL;
    char *vz = NULL;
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
    r = sc_pathz(v, vn, vstack, sizeof vstack, &vz);
    if (r != SC_OK) {
        if (kz != kstack)
            free(kz);
        errno = (r == -SC_E_INVAL) ? EINVAL : ENOMEM;
        return r;
    }
    if (setenv(kz, vz, 1) != 0) {
        e = errno;
        if (kz != kstack)
            free(kz);
        if (vz != vstack)
            free(vz);
        errno = e;
        return sc_errmap(e);
    }
    if (kz != kstack)
        free(kz);
    if (vz != vstack)
        free(vz);
    return SC_OK;
}
