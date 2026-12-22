#include <errno.h>

#include "craft_os.h"

int sc_os_raw_error(void)
{
    return errno;
}
