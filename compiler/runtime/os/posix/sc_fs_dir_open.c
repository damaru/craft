#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "safec_os.h"

#include "internal.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_DIRECTORY
#define O_DIRECTORY 0
#endif

int sc_fs_dir_open(const uint8_t *p, size_t n, sc_dir_t *d)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    struct sc_dir_impl *impl;
    DIR *dp;
    int saved = errno;
    int fd;
    int r;
    int e;

    if (d == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    memset(d->bytes, 0, sizeof d->bytes);
    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    fd = open(z, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) {
        e = errno;
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
    dp = fdopendir(fd);
    if (dp == NULL) {
        e = errno;
        (void)close(fd);
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
    if (z != stack)
        free(z);
    impl = SC_DIR_IMPL(d);
    impl->dir = dp;
    impl->fd = fd;
    impl->eof = 0;
    impl->err = 0;
    errno = saved;
    return SC_OK;
}
