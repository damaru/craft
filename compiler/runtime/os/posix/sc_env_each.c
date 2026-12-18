#include <stddef.h>
#include <stdint.h>

#include "safec_os.h"

#include "internal.h"

int sc_env_each(int (*cb)(void *, const uint8_t *, size_t, const uint8_t *, size_t),
                void *ctx)
{
    const struct sc_env_entry *e;
    size_t n;
    size_t i;

    if (cb == NULL)
        return -SC_E_INVAL;
    e = sc_env_snapshot(&n);
    for (i = 0; i < n; i++) {
        int r = cb(ctx, e[i].name, e[i].name_len, e[i].value, e[i].value_len);

        if (r != 0)
            return r < 0 ? r : SC_OK;
    }
    return SC_OK;
}
