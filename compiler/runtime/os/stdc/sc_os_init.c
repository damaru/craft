#include <stddef.h>

#include "craft_os.h"

#include "internal.h"

int sc_os_int_argc = 0;
char **sc_os_int_argv = NULL;

void sc_os_init(int argc, char **argv)
{
    /* C99 5.1.2.2.1p2: argc/argv live for the whole program; store them
       without copying.  The stdc profile has no environment snapshot to
       build (env_get reads C getenv directly). */
    sc_os_int_argc = argc;
    sc_os_int_argv = argv;
}
