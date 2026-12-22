#include <stdio.h>

#include "craft_os.h"
#include "craft_thread.h"

void sc_stdio_lock(void)
{
#if SC_THREAD_PARALLEL
    flockfile(stdout);
    flockfile(stderr);
#endif
}
