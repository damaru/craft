#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/wait.h>

#include "craft_os.h"

#include "internal.h"

int sc_proc_system(const uint8_t *cmd, size_t n, int *raw)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    int saved = errno;
    int r;
    int st;

    sc_proc_reap();
    if (raw != NULL)
        *raw = 0;
    r = sc_pathz(cmd, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = r == -SC_E_INVAL ? EINVAL : ENOMEM;
        return r;
    }
    st = system(z);
    if (z != stack)
        free(z);
    if (st == -1) {
        int e = errno;

        errno = e;
        return -SC_E_OTHER;
    }
    if (raw != NULL) {
        if (WIFEXITED(st))
            *raw = WEXITSTATUS(st);
        else if (WIFSIGNALED(st))
            *raw = -WTERMSIG(st);
        else
            *raw = 0;
    }
    errno = saved;
    return SC_OK;
}
