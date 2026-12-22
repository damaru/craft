#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

int sc_fs_copy(const uint8_t *from, size_t from_n, const uint8_t *to,
               size_t to_n, uint64_t *copied)
{
    char stack1[SC_PATHZ_STACK];
    char stack2[SC_PATHZ_STACK];
    char *z1 = NULL;
    char *z2 = NULL;
    struct stat st;
    uint8_t buf[16384];
    uint64_t total = 0;
    int saved = errno;
    int src = -1;
    int dst = -1;
    int r;
    int e;

    if (copied == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *copied = 0;
    r = sc_pathz(from, from_n, stack1, sizeof stack1, &z1);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    r = sc_pathz(to, to_n, stack2, sizeof stack2, &z2);
    if (r != SC_OK) {
        if (z1 != stack1)
            free(z1);
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    src = open(z1, O_RDONLY | O_CLOEXEC);
    if (src < 0) {
        e = errno;
        goto fail;
    }
    if (fstat(src, &st) != 0) {
        e = errno;
        goto fail;
    }
    if (S_ISDIR(st.st_mode)) {
        e = EISDIR;
        goto fail;
    }
    dst = open(z2, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, (mode_t)0666);
    if (dst < 0) {
        e = errno;
        goto fail;
    }
    for (;;) {
        ssize_t nr;
        size_t off = 0;

        for (;;) {
            nr = read(src, buf, sizeof buf);
            if (nr < 0 && errno == EINTR)
                continue;
            break;
        }
        if (nr < 0) {
            e = errno;
            goto fail;
        }
        if (nr == 0)
            break;
        while (off < (size_t)nr) {
            ssize_t nw;

            nw = write(dst, buf + off, (size_t)nr - off);
            if (nw < 0) {
                if (errno == EINTR)
                    continue;
                e = errno;
                goto fail;
            }
            if (nw == 0) {
                e = EIO;
                goto fail;
            }
            off += (size_t)nw;
            total += (uint64_t)nw;
            *copied = total;
        }
    }
    if (fchmod(dst, (mode_t)(st.st_mode & 07777)) != 0) {
        e = errno;
        goto fail;
    }
    if (close(dst) != 0) {
        e = errno;
        dst = -1;
        goto fail;
    }
    dst = -1;
    if (close(src) != 0) {
        e = errno;
        src = -1;
        goto fail;
    }
    src = -1;
    if (z1 != stack1)
        free(z1);
    if (z2 != stack2)
        free(z2);
    errno = saved;
    return SC_OK;

fail:
    if (dst >= 0)
        (void)close(dst);
    if (src >= 0)
        (void)close(src);
    if (z1 != stack1)
        free(z1);
    if (z2 != stack2)
        free(z2);
    errno = e;
    return sc_errmap(e);
}
