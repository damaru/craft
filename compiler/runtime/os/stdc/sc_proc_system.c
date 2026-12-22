#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "craft_os.h"

#include "internal.h"

int sc_proc_system(const uint8_t *cmd, size_t n, int *raw)
{
    char stack[4096];
    char *s = stack;
    int saved = errno;
    int r;

    if (raw != NULL)
        *raw = 0;
    if (cmd == NULL && n != 0)
        return -SC_E_INVAL;
    if (n > 0 && memchr(cmd, 0, n) != NULL)
        return -SC_E_INVAL;
    if (n == SIZE_MAX)
        return -SC_E_NOMEM;
    if (n + 1 > sizeof stack) {
        s = (char *)malloc(n + 1);
        if (s == NULL)
            return -SC_E_NOMEM;
    }
    if (n > 0)
        memcpy(s, cmd, n);
    s[n] = '\0';
    r = system(s);
    if (s != stack)
        free(s);
    if (r == -1) {
        if (raw != NULL)
            *raw = -1;
        return -SC_E_OTHER;
    }
    /* The stdc profile has only C99: the raw value is the exit code and the
       child is never reported as signaled (spec/lib/process.md section 9). */
    if (raw != NULL)
        *raw = r;
    errno = saved;
    return SC_OK;
}
