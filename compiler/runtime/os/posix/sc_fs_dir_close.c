#include <dirent.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "safec_os.h"

#include "internal.h"

void sc_fs_dir_close(sc_dir_t *d)
{
    struct sc_dir_impl *impl;
    int saved = errno;

    if (d == NULL)
        return;
    impl = SC_DIR_IMPL(d);
    if (impl->dir != NULL)
        (void)closedir((DIR *)impl->dir);
    memset(d->bytes, 0, sizeof d->bytes);
    errno = saved;
}
