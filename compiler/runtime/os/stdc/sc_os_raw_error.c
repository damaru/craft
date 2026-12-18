#include <errno.h>

#include "safec_os.h"

int sc_os_raw_error(void)
{
    return errno;
}
