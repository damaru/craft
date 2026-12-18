#include <stdio.h>

#include "safec_os.h"
#include "safec_thread.h"

void sc_stdio_lock(void)
{
#if SC_THREAD_PARALLEL
    flockfile(stdout);
    flockfile(stderr);
#endif
}
