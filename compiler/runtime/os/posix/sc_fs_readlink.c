#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

int sc_fs_readlink(const uint8_t *p, size_t n, uint8_t *buf, size_t cap,
                   size_t *need)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    uint8_t sbuf[512];
    uint8_t *tmp = sbuf;
    size_t size = sizeof sbuf;
    size_t len;
    size_t m;
    ssize_t r;
    int saved = errno;
    int pr;
    int e;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    pr = sc_pathz(p, n, stack, sizeof stack, &z);
    if (pr != SC_OK) {
        errno = (pr == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return pr;
    }
    for (;;) {
        r = readlink(z, (char *)tmp, size);
        if (r < 0) {
            e = errno;
            if (tmp != sbuf)
                free(tmp);
            if (z != stack)
                free(z);
            errno = e;
            return sc_errmap(e);
        }
        if ((size_t)r < size) {
            len = (size_t)r;
            break;
        }
        if (size > SIZE_MAX / 2) {
            if (tmp != sbuf)
                free(tmp);
            if (z != stack)
                free(z);
            errno = ENOMEM;
            return -SC_E_NOMEM;
        }
        {
            size_t nsize = size * 2;
            uint8_t *ntmp = (uint8_t *)malloc(nsize);

            if (ntmp == NULL) {
                if (tmp != sbuf)
                    free(tmp);
                if (z != stack)
                    free(z);
                errno = ENOMEM;
                return -SC_E_NOMEM;
            }
            memcpy(ntmp, tmp, size);
            if (tmp != sbuf)
                free(tmp);
            tmp = ntmp;
            size = nsize;
        }
    }
    m = len < cap ? len : cap;
    if (m > 0)
        memcpy(buf, tmp, m);
    if (cap > m)
        buf[m] = 0;
    *need = len;
    if (tmp != sbuf)
        free(tmp);
    if (z != stack)
        free(z);
    errno = saved;
    return SC_OK;
}
