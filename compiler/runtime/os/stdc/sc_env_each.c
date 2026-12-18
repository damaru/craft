#include <stddef.h>
#include <stdint.h>

#include "safec_os.h"

#include "internal.h"

int sc_env_each(int (*cb)(void *, const uint8_t *, size_t, const uint8_t *, size_t),
                void *ctx)
{
    /* C99 provides no portable environment enumeration (no environ); the
       stdc profile leaves env_vars undeclared (SC_HAS_ENV is 0) and only
       env_get through C getenv is part of the capability surface. */
    (void)ctx;
    if (cb == NULL)
        return -SC_E_INVAL;
    return -SC_E_UNSUPPORTED;
}
