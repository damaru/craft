#include "safec_platform.h"

#include <errno.h>

int sc_errno_get(void)
{
    return errno;
}
