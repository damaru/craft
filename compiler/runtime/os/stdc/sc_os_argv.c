#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

const uint8_t *sc_os_argv(size_t i, size_t *len)
{
    const char *s;

    if (len != NULL)
        *len = 0;
    if (sc_os_int_argc <= 0 || sc_os_int_argv == NULL)
        return NULL;
    if (i >= (size_t)sc_os_int_argc)
        return NULL;
    s = sc_os_int_argv[i];
    if (s == NULL)
        return NULL;
    if (len != NULL)
        *len = strlen(s);
    return (const uint8_t *)s;
}
