#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "craft_os.h"

#include "internal.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_DIRECTORY
#define O_DIRECTORY 0
#endif
#ifndef O_NOFOLLOW
#define O_NOFOLLOW 0
#endif

static int fs_remove_tree_at(int parent, const char *name)
{
    struct stat st;
    DIR *dp;
    int fd;
    int dfd;
    int r;

    if (fstatat(parent, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
        return sc_errmap(errno);
    if (!S_ISDIR(st.st_mode)) {
        if (unlinkat(parent, name, 0) != 0)
            return sc_errmap(errno);
        return SC_OK;
    }
    fd = openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0)
        return sc_errmap(errno);
    dp = fdopendir(fd);
    if (dp == NULL) {
        int e = errno;

        (void)close(fd);
        errno = e;
        return sc_errmap(e);
    }
    dfd = dirfd(dp);
    for (;;) {
        struct dirent *de;

        errno = 0;
        de = readdir(dp);
        if (de == NULL) {
            if (errno != 0) {
                int e = errno;

                (void)closedir(dp);
                errno = e;
                return sc_errmap(e);
            }
            break;
        }
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        r = fs_remove_tree_at(dfd, de->d_name);
        if (r != SC_OK) {
            int e = errno;

            (void)closedir(dp);
            errno = e;
            return r;
        }
    }
    if (closedir(dp) != 0)
        return sc_errmap(errno);
    if (unlinkat(parent, name, AT_REMOVEDIR) != 0)
        return sc_errmap(errno);
    return SC_OK;
}

int sc_fs_remove_tree(const uint8_t *p, size_t n)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    int saved = errno;
    int r;
    int e;

    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    r = fs_remove_tree_at(AT_FDCWD, z);
    e = errno;
    if (z != stack)
        free(z);
    if (r != SC_OK) {
        errno = e;
        return r;
    }
    errno = saved;
    return SC_OK;
}
