#include <errno.h>
#include <stdint.h>
#include <time.h>

#include "craft_os.h"

int sc_time_mono(uint64_t *secs, uint32_t *nanos)
{
    struct timespec ts;
    int saved = errno;
    int r;
    int e;

    if (secs == NULL || nanos == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    do {
        r = clock_gettime(CLOCK_MONOTONIC, &ts);
    } while (r != 0 && errno == EINTR);
    if (r != 0) {
        e = errno;
        errno = e;
        if (e == EINVAL || e == ENOSYS)
            return -SC_E_UNSUPPORTED;
        return -SC_E_OTHER;
    }
    if (ts.tv_sec < 0) {
        errno = EOVERFLOW;
        return -SC_E_OTHER;
    }
    *secs = (uint64_t)ts.tv_sec;
    *nanos = (uint32_t)ts.tv_nsec;
    errno = saved;
    return SC_OK;
}
