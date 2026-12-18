#include <errno.h>
#include <stdint.h>
#include <time.h>

#include "safec_os.h"

int sc_time_local_offset(int64_t unix_secs, int *offset_min)
{
    time_t t;
    struct tm lt;
    int saved = errno;
    int e;

    if (offset_min == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    t = (time_t)unix_secs;
    if ((int64_t)t != unix_secs) {
        errno = EOVERFLOW;
        return -SC_E_UNSUPPORTED;
    }
    tzset();
    if (localtime_r(&t, &lt) == NULL) {
        e = errno;
        errno = e;
        if (e == EOVERFLOW)
            return -SC_E_UNSUPPORTED;
        return -SC_E_OTHER;
    }
#if defined(__USE_MISC) || defined(__APPLE__) || defined(__FreeBSD__) || \
    defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__)
    *offset_min = (int)(lt.tm_gmtoff / 60);
#else
    (void)lt;
    errno = ENOSYS;
    return -SC_E_UNSUPPORTED;
#endif
    errno = saved;
    return SC_OK;
}
