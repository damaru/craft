#include <stdio.h>

#include "craft_os.h"
#include "craft_thread.h"

void sc_stdio_unlock(void)
{
#if SC_THREAD_PARALLEL
    funlockfile(stderr);
    funlockfile(stdout);
#endif
}
