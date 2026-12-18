#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

int sc_os_hostname(uint8_t *buf, size_t cap, size_t *need)
{
    char tmp[1024];
    int saved = errno;
    size_t len;
    size_t m;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    tmp[0] = '\0';
    if (gethostname(tmp, sizeof tmp) != 0) {
        int e = errno;

        errno = e;
        return sc_errmap(e);
    }
    tmp[sizeof tmp - 1] = '\0';
    len = strlen(tmp);
    *need = len;
    if (cap == 0) {
        errno = saved;
        return SC_OK;
    }
    m = len < cap ? len : cap;
    if (m > 0)
        memcpy(buf, tmp, m);
    if (cap > m)
        buf[m] = '\0';
    errno = saved;
    return SC_OK;
}
