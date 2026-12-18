#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

int sc_env_get(const uint8_t *k, size_t kn, const uint8_t **v, size_t *vn)
{
    const struct sc_env_entry *e;
    size_t n;
    size_t i;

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
    e = sc_env_snapshot(&n);
    for (i = 0; i < n; i++) {
        if (e[i].name_len == kn && memcmp(e[i].name, k, kn) == 0) {
            *v = e[i].value;
            *vn = e[i].value_len;
            return SC_OK;
        }
    }
    return -SC_E_NOTFOUND;
}
