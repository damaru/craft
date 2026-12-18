#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "safec_os.h"

#include "internal.h"

#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__NetBSD__) || \
    defined(__OpenBSD__) || defined(__DragonFly__)
#define SC_ST_ATIM(s) ((s)->st_atimespec)
#define SC_ST_MTIM(s) ((s)->st_mtimespec)
#else
#define SC_ST_ATIM(s) ((s)->st_atim)
#define SC_ST_MTIM(s) ((s)->st_mtim)
#endif

static int fs_stat_kind(mode_t m)
{
    if (S_ISREG(m))
        return SC_OS_FKIND_FILE;
    if (S_ISDIR(m))
        return SC_OS_FKIND_DIR;
    if (S_ISLNK(m))
        return SC_OS_FKIND_SYMLINK;
    return SC_OS_FKIND_OTHER;
}

static void fs_fill_stat(const struct stat *st, sc_stat *out)
{
    out->len = st->st_size >= 0 ? (uint64_t)st->st_size : 0;
    out->kind = fs_stat_kind(st->st_mode);
    out->mode = (uint32_t)(st->st_mode & 07777);
    out->mtime_s = (int64_t)SC_ST_MTIM(st).tv_sec;
    out->mtime_ns = (uint32_t)SC_ST_MTIM(st).tv_nsec;
    out->atime_s = (int64_t)SC_ST_ATIM(st).tv_sec;
    out->atime_ns = (uint32_t)SC_ST_ATIM(st).tv_nsec;
    out->has_m = 1;
    out->has_a = 1;
    out->ctime_s = 0;
    out->ctime_ns = 0;
    out->has_c = 0;
#if defined(__APPLE__) || defined(__FreeBSD__)
    out->ctime_s = (int64_t)st->st_birthtimespec.tv_sec;
    out->ctime_ns = (uint32_t)st->st_birthtimespec.tv_nsec;
    out->has_c = 1;
#endif
}

int sc_fs_stat(const uint8_t *p, size_t n, int follow, sc_stat *out)
{
    char stack[SC_PATHZ_STACK];
    char *z = NULL;
    struct stat st;
    int saved = errno;
    int r;
    int e;

    if (out == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    r = sc_pathz(p, n, stack, sizeof stack, &z);
    if (r != SC_OK) {
        errno = (r == -SC_E_NOMEM) ? ENOMEM : EINVAL;
        return r;
    }
    r = follow ? stat(z, &st) : lstat(z, &st);
    if (r != 0) {
        e = errno;
        if (z != stack)
            free(z);
        errno = e;
        return sc_errmap(e);
    }
    fs_fill_stat(&st, out);
    if (z != stack)
        free(z);
    errno = saved;
    return SC_OK;
}
