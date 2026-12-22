#include <errno.h>
#include <stdint.h>
#include <time.h>

#include "craft_os.h"

int sc_time_wall(int64_t *secs, uint32_t *nanos, uint32_t *res_ns)
{
    int saved = errno;
    time_t t;

    if (secs == NULL || nanos == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *secs = 0;
    *nanos = 0;
    if (res_ns != NULL)
        *res_ns = 0;
    /* The core C99 fallback of spec/lib/time.md section 9: whole seconds with
       one-second resolution (nanos == 0).  A time() failure reports the Unix
       epoch and unknown resolution (0), never a trap. */
    t = time(NULL);
    if (t == (time_t)-1) {
        errno = saved;
        return SC_OK;
    }
    *secs = (int64_t)t;
    *nanos = 0;
    if (res_ns != NULL)
        *res_ns = 1000000000u;
    errno = saved;
    return SC_OK;
}
