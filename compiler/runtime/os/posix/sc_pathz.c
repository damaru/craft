#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

int sc_pathz(const uint8_t *p, size_t n, char *stack, size_t stack_cap,
             char **out)
{
    char *dst;

    if (out == NULL)
        return -SC_E_INVAL;
    if (p == NULL && n != 0)
        return -SC_E_INVAL;
    if (n > 0 && memchr(p, 0, n) != NULL)
        return -SC_E_INVAL;
    if (n == SIZE_MAX)
        return -SC_E_NOMEM;
    if (n < stack_cap && stack != NULL) {
        dst = stack;
    } else {
        dst = (char *)malloc(n + 1);
        if (dst == NULL)
            return -SC_E_NOMEM;
    }
    if (n > 0)
        memcpy(dst, p, n);
    dst[n] = '\0';
    *out = dst;
    return SC_OK;
}
