#include <errno.h>
#include <stddef.h>
#include <unistd.h>

#include "safec_os.h"

size_t sc_os_parallelism(void)
{
    int saved = errno;
    long n = sysconf(_SC_NPROCESSORS_ONLN);

    if (n <= 0)
        n = sysconf(_SC_NPROCESSORS_CONF);
    errno = saved;
    if (n <= 0)
        return 1;
    return (size_t)n;
}
