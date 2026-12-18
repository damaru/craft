#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>

#include "safec_os.h"

#include "internal.h"

static int fs_dirent_kind_mode(mode_t m)
{
    if (S_ISREG(m))
        return SC_OS_FKIND_FILE;
    if (S_ISDIR(m))
        return SC_OS_FKIND_DIR;
    if (S_ISLNK(m))
        return SC_OS_FKIND_SYMLINK;
    return SC_OS_FKIND_OTHER;
}

static int fs_dirent_kind_at(int dfd, const char *name)
{
    struct stat st;

    if (fstatat(dfd, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
        return -1;
    return fs_dirent_kind_mode(st.st_mode);
}

int sc_fs_dir_next(sc_dir_t *d, sc_dirent *e, int *done)
{
    struct sc_dir_impl *impl;
    int saved = errno;

    if (d == NULL || e == NULL || done == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *done = 0;
    impl = SC_DIR_IMPL(d);
    if (impl->dir == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (impl->eof) {
        *done = 1;
        errno = saved;
        return SC_OK;
    }
    for (;;) {
        struct dirent *de;
        size_t len;
        int kind;

        errno = 0;
        de = readdir((DIR *)impl->dir);
        if (de == NULL) {
            int er = errno;

            if (er != 0)
                return sc_errmap(er);
            impl->eof = 1;
            *done = 1;
            errno = saved;
            return SC_OK;
        }
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        len = strlen(de->d_name);
        if (len > sizeof e->name) {
            errno = ENAMETOOLONG;
            return -SC_E_INVAL;
        }
#ifdef DT_UNKNOWN
        if (de->d_type == DT_UNKNOWN) {
            kind = fs_dirent_kind_at(impl->fd, de->d_name);
            if (kind < 0) {
                int er = errno;

                return sc_errmap(er);
            }
        } else if (de->d_type == DT_REG) {
            kind = SC_OS_FKIND_FILE;
        } else if (de->d_type == DT_DIR) {
            kind = SC_OS_FKIND_DIR;
        } else if (de->d_type == DT_LNK) {
            kind = SC_OS_FKIND_SYMLINK;
        } else {
            kind = SC_OS_FKIND_OTHER;
        }
#else
        kind = fs_dirent_kind_at(impl->fd, de->d_name);
        if (kind < 0) {
            int er = errno;

            return sc_errmap(er);
        }
#endif
        if (len > 0)
            memcpy(e->name, de->d_name, len);
        if (len < sizeof e->name)
            e->name[len] = 0;
        e->nlen = len;
        e->kind = kind;
        errno = saved;
        return SC_OK;
    }
}
