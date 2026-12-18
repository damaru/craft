#include <stdio.h>

#include "safec_os.h"
#include "safec_thread.h"

void sc_stdio_unlock(void)
{
#if SC_THREAD_PARALLEL
    funlockfile(stderr);
    funlockfile(stdout);
#endif
}
