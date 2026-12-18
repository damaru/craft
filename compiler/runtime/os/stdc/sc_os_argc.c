#include <stddef.h>

#include "safec_os.h"

#include "internal.h"

size_t sc_os_argc(void)
{
    if (sc_os_int_argc <= 0)
        return 0;
    return (size_t)sc_os_int_argc;
}
