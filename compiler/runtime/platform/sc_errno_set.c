#include "craft_platform.h"

#include <errno.h>

void sc_errno_set(int v)
{
    errno = v;
}
