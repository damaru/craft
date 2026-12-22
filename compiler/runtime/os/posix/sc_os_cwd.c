#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

static int sc_os_cwd_emit(const char *s, size_t len, uint8_t *buf, size_t cap,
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

int sc_os_cwd(uint8_t *buf, size_t cap, size_t *need)
{
    char stack[256];
    char *tmp = stack;
    size_t size = sizeof stack;
    int saved = errno;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    for (;;) {
        if (getcwd(tmp, size) != NULL) {
            size_t len = strlen(tmp);
            int rc = sc_os_cwd_emit(tmp, len, buf, cap, need);

            if (rc == SC_OK)
                errno = saved;
            if (tmp != stack)
                free(tmp);
            return rc;
        }
        if (errno != ERANGE) {
            int e = errno;

            if (tmp != stack)
                free(tmp);
            errno = e;
            return sc_errmap(e);
        }
        if (tmp != stack)
            free(tmp);
        if (size > SIZE_MAX / 2) {
            errno = ENOMEM;
            return -SC_E_NOMEM;
        }
        size *= 2;
        tmp = (char *)malloc(size);
        if (tmp == NULL) {
            errno = ENOMEM;
            return -SC_E_NOMEM;
        }
    }
}
