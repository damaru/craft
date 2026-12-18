#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

static int sc_os_temp_emit(const char *s, size_t len, uint8_t *buf, size_t cap,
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

int sc_os_temp_dir(uint8_t *buf, size_t cap, size_t *need)
{
    const char *t;
    int saved = errno;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    t = getenv("TMPDIR");
    if (t == NULL || t[0] == '\0')
        t = "/tmp";
    {
        int r = sc_os_temp_emit(t, strlen(t), buf, cap, need);

        if (r == SC_OK)
            errno = saved;
        return r;
    }
}
