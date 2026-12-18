#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

static int sc_os_exe_emit(const char *s, size_t len, uint8_t *buf, size_t cap,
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

int sc_os_exe_path(uint8_t *buf, size_t cap, size_t *need)
{
#if defined(__linux__)
    const char *path = "/proc/self/exe";
#elif defined(__FreeBSD__) || defined(__DragonFly__)
    const char *path = "/proc/curproc/file";
#else
    (void)buf;
    (void)cap;
    if (need != NULL)
        *need = 0;
    errno = ENOSYS;
    return -SC_E_UNSUPPORTED;
#endif
    size_t size = 256;
    char *tmp;
    int saved = errno;

    if (need == NULL || (buf == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *need = 0;
    tmp = (char *)malloc(size);
    if (tmp == NULL) {
        errno = ENOMEM;
        return -SC_E_NOMEM;
    }
    for (;;) {
        ssize_t r = readlink(path, tmp, size);

        if (r < 0) {
            int e = errno;

            free(tmp);
            errno = e;
            return sc_errmap(e);
        }
        if ((size_t)r < size) {
            size_t len = (size_t)r;
            int rc = sc_os_exe_emit(tmp, len, buf, cap, need);

            if (rc == SC_OK)
                errno = saved;
            free(tmp);
            return rc;
        }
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
