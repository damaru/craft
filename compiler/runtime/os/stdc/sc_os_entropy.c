#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include "safec_os.h"
#include "safec_platform.h"

#include "internal.h"

int sc_os_entropy(uint8_t *buf, size_t n)
{
    if (buf == NULL && n > 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (n == 0)
        return SC_OK;
    /* The stdc profile has no generator of its own: it forwards to the
       platform hook (bindings.md section 6.3). */
    return sc_platform_entropy(buf, n);
}
