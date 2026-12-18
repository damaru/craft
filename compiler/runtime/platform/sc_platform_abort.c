#include "safec_platform.h"

#include <stdlib.h>

SC_NORETURN void sc_platform_abort(void)
{
    abort();
}
