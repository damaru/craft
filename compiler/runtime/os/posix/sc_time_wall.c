#include <errno.h>
#include <stdint.h>
#include <time.h>

#include "safec_os.h"

int sc_time_wall(int64_t *secs, uint32_t *nanos, uint32_t *res_ns)
{
    struct timespec ts;
    struct timespec res;
    int saved = errno;
    int r;
    int e;

    if (secs == NULL || nanos == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (res_ns != NULL)
        *res_ns = 0;
    do {
        r = clock_gettime(CLOCK_REALTIME, &ts);
    } while (r != 0 && errno == EINTR);
    if (r != 0) {
        e = errno;
        errno = e;
        if (e == EINVAL || e == ENOSYS)
            return -SC_E_UNSUPPORTED;
        return -SC_E_OTHER;
    }
    *secs = (int64_t)ts.tv_sec;
    *nanos = (uint32_t)ts.tv_nsec;
    if (res_ns != NULL && clock_getres(CLOCK_REALTIME, &res) == 0) {
        if (res.tv_sec == 0 && res.tv_nsec > 0 &&
            (uint64_t)res.tv_nsec <= (uint64_t)UINT32_MAX) {
            *res_ns = (uint32_t)res.tv_nsec;
        } else if (res.tv_sec > 0 && res.tv_nsec >= 0) {
            uint64_t total = (uint64_t)res.tv_sec * 1000000000ull +
                             (uint64_t)res.tv_nsec;

            if (total <= UINT32_MAX)
                *res_ns = (uint32_t)total;
        }
    }
    errno = saved;
    return SC_OK;
}
