#include <stddef.h>

#include "craft_os.h"

#include "internal.h"

int sc_os_int_argc = 0;
char **sc_os_int_argv = NULL;

void sc_os_init(int argc, char **argv)
{
    sc_os_int_argc = argc;
    sc_os_int_argv = argv;
    sc_env_snapshot_init();
}
