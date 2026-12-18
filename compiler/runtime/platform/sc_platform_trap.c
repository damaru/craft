#include "safec_platform.h"

#include <stdio.h>

void sc_platform_trap(const uint8_t *msg, size_t len)
{
    if (len > 0)
        (void)fwrite(msg, 1, len, stderr);
}
