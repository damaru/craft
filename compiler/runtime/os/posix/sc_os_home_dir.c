#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "craft_os.h"

#include "internal.h"

static int sc_os_home_emit(const char *s, size_t len, uint8_t *buf, size_t cap,
                           size_t *need)
{
    size_t m;

    *need = len;
    if (buf == NULL && cap > 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (cap == 0)
        return SC_OK;
    m = len < cap ? len : cap;
    if (m > 0)
        memcpy(buf, s, m);
    if (cap > m)
        buf[m] = '\0';
    return SC_OK;
}

int sc_os_home_dir(uint8_t *buf, size_t cap, size_t *need)
{
    const char *h;
    int saved = errno;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    h = getenv("HOME");
    if (h == NULL || h[0] == '\0')
        return -SC_E_NOTFOUND;
    {
        int r = sc_os_home_emit(h, strlen(h), buf, cap, need);

        if (r == SC_OK)
            errno = saved;
        return r;
    }
}
