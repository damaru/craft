#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "craft_os.h"

#include "internal.h"

int sc_env_get(const uint8_t *k, size_t kn, const uint8_t **v, size_t *vn)
{
    char stack[256];
    char *key = stack;
    int saved = errno;
    const char *val;

    if (v != NULL)
        *v = NULL;
    if (vn != NULL)
        *vn = 0;
    if (v == NULL || vn == NULL)
        return -SC_E_INVAL;
    if (k == NULL || kn == 0)
        return -SC_E_NOTFOUND;
    if (memchr(k, '=', kn) != NULL || memchr(k, 0, kn) != NULL)
        return -SC_E_NOTFOUND;
    if (kn == SIZE_MAX)
        return -SC_E_NOMEM;
    if (kn + 1 > sizeof stack) {
        key = (char *)malloc(kn + 1);
        if (key == NULL)
            return -SC_E_NOMEM;
    }
    memcpy(key, k, kn);
    key[kn] = '\0';
    val = getenv(key);
    if (key != stack)
        free(key);
    if (val == NULL)
        return -SC_E_NOTFOUND;
    *v = (const uint8_t *)val;
    *vn = strlen(val);
    errno = saved;
    return SC_OK;
}
