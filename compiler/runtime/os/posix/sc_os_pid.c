#include <stdint.h>
#include <unistd.h>

#include "craft_os.h"

uint32_t sc_os_pid(void)
{
    return (uint32_t)getpid();
}
