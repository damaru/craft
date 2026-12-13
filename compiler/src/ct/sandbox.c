#define _POSIX_C_SOURCE 200809L

#include "embed.h"
#include <stdarg.h>

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "sema/fsutil.h"
#include "sema/sema.h"

/* The sandbox of spec/lib/meta.md §5.4 is a promise, not a best-effort guard:
 * "An absolute path, or a path whose resolution (after `..` and symlinks)
 * leaves every permitted root, is E611 unless the directory is permitted
 * explicitly with `--embed-allow=DIR`", and §6 says "embed can read arbitrary
 * files at compile time; the sandbox (§5.4) is the only protection and is on
 * by default".  The spec names no concurrency caveat, so the check and the
 * read must be one operation on one file.
 *
 * They used to be three path-based calls -- stat for regular-file, stat for
 * the size, fopen/read for the bytes -- so a file replaced by a symlink
 * between the first stat and the read was read from wherever the symlink
 * pointed (CT-H8, review 3.3d).  `fs_realpath` already resolves the symlinks
 * the *user* wrote; everything after that is resolved once and the bytes come
 * from the descriptor that was vetted:
 *
 *   1. realpath(candidate) gives the path with every symlink resolved;
 *   2. `open_vetted` opens that path component by component with O_NOFOLLOW,
 *      so a component swapped for a symlink after the resolution is refused
 *      (ELOOP/ENOTDIR) instead of followed outside the root;
 *   3. fstat on the *descriptor* decides regular-file and size, and read(2)
 *      on the same descriptor supplies the bytes, so no replacement between
 *      the checks and the read can change what is read.
 */

static char *dup_path(const char *p) {
    size_t n = strlen(p) + 1;
    char *out = xmalloc(n);

    memcpy(out, p, n);
    return out;
}

/* Open REAL, which is already free of symlinks, without following any
 * symlink: each component is opened relative to the previous descriptor with
 * O_NOFOLLOW. */
static int open_vetted(const char *real) {
    char *copy = dup_path(real);
    char *p = copy;
    int dir = open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC);

    if (dir < 0) {
        free(copy);
        return -1;
    }
    while (*p) {
        char *slash;
        bool last;
        int fd;

        while (*p == '/')
            p++;
        if (!*p)
            break;
        slash = strchr(p, '/');
        last = slash == NULL;
        if (slash)
            *slash = '\0';
        fd = openat(dir, p, O_RDONLY | O_CLOEXEC | O_NOFOLLOW |
                                 (last ? 0 : O_DIRECTORY));
        close(dir);
        if (fd < 0) {
            free(copy);
            return -1;
        }
        dir = fd;
        if (last)
            break;
        p = slash + 1;
    }
    free(copy);
    return dir;
}

/* Everything the descriptor holds, stopping one byte past MAX so the caller
 * can tell "exactly MAX" from "more than MAX".  The bytes come from the
 * descriptor, not from the length fstat reported, so the limit is enforced on
 * what is actually read: a file whose st_size is not its readable length
 * (procfs reports 0) used to pass the size check however small the limit was
 * and then be embedded whole (review 3.3d, the pre-materialisation check). */
static char *read_fd(int fd, uint64_t max, size_t *outn, bool *over, int *err) {
    size_t n = 0, cap = 4096;
    char *buf = xmalloc(cap);

    if (max == UINT64_MAX)
        max--;
    *over = false;
    for (;;) {
        uint64_t want = max - n + 1;      /* at most max+1 bytes in total */
        size_t room;
        ssize_t r;

        if (n + 1 >= cap) {
            cap = cap * 2 > n + 2 ? cap * 2 : n + 2;
            buf = xrealloc(buf, cap);
        }
        room = cap - 1 - n;
        if (want < room)
            room = (size_t)want;
        r = read(fd, buf + n, room);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            free(buf);
            *err = 1;
            return NULL;
        }
        if (r == 0)
            break;
        n += (size_t)r;
        if ((uint64_t)n > max) {
            *over = true;
            break;
        }
    }
    if (n + 1 > cap) {
        cap = n + 1;
        buf = xrealloc(buf, cap);
    }
    buf[n] = 0;
    *outn = n;
    *err = 0;
    return buf;
}

static bool under(const char *root, const char *p) {
    size_t n = strlen(root);

    if (n == 1 && root[0] == '/')
        return p[0] == '/';
    return strncmp(root, p, n) == 0 && (p[n] == '/' || p[n] == '\0');
}

static int root_of(char *const *croot, uint32_t n, uint32_t first, const char *real) {
    for (uint32_t i = first; i < n; i++)
        if (croot[i] && under(croot[i], real))
            return (int)i;
    return -1;
}

static const char *rel_from(Sema *s, const char *root, const char *real) {
    size_t n = strlen(root);
    const char *r = real + n;
    size_t len;

    while (*r == '/')
        r++;
    len = strlen(r);
    {
        char *out = arena_alloc(s->arena, len + 1);

        memcpy(out, r, len + 1);
        return out;
    }
}

static void free_roots(char **croot, uint32_t n) {
    for (uint32_t i = 0; i < n; i++)
        free(croot[i]);
    free(croot);
}

static void diag(Sema *s, unsigned code, Pos at, const char *fmt, ...) {
    va_list ap;
    char msg[512];

    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    diag_add(s->diags, SEV_ERROR, code, at, "%s", msg);
}

int sb_read(Sema *s, const SbRoots *roots, const char *path, uint64_t max, Pos at,
            const char *who, SbFile *out) {
    uint32_t nall = 1 + roots->ninc + roots->nallow;
    const char **all = xmalloc(nall * sizeof *all);
    char **croot = xcalloc(nall, sizeof *croot);
    const char **cand = xmalloc(nall * sizeof *cand);
    uint32_t ncand = 0, allow_first;
    bool absolute = path[0] == '/';
    bool escaped = false;
    int rc = 1;
    uint32_t i;

    all[0] = roots->base;
    for (i = 0; i < roots->ninc; i++)
        all[1 + i] = roots->inc[i];
    for (i = 0; i < roots->nallow; i++)
        all[1 + roots->ninc + i] = roots->allow[i];
    allow_first = 1 + roots->ninc;

    for (i = 0; i < nall; i++)
        if (all[i])
            croot[i] = fs_realpath(all[i]);

    if (absolute) {
        cand[ncand++] = dup_path(path);
    } else {
        for (i = 0; i < nall; i++)
            if (all[i])
                cand[ncand++] = fs_join(all[i], path);
    }

    for (i = 0; i < ncand; i++) {
        char *real = fs_realpath(cand[i]);
        struct stat st;
        int kind, fd, err;
        bool over;
        long long sz;
        size_t n;
        char *data;

        if (!real)
            continue;
        kind = root_of(croot, nall, absolute ? allow_first : 0, real);
        if (kind < 0) {
            escaped = true;
            free(real);
            continue;
        }
        fd = open_vetted(real);
        if (fd < 0) {
            /* Missing, or a component became a symlink after the resolution
               above: either way this candidate cannot be read, and the next
               root may still supply it. */
            free(real);
            continue;
        }
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
            diag(s, 612, at, "%s: '%s' is not a regular file", who, path);
            close(fd);
            free(real);
            goto done;
        }
        sz = (long long)st.st_size;
        if (sz < 0) {
            diag(s, 610, at, "%s: cannot read '%s'", who, path);
            close(fd);
            free(real);
            goto done;
        }
        if ((uint64_t)sz > max) {
            diag(s, 613, at, "%s: '%s' is %lld bytes, above the embed limit of %llu",
                 who, path, sz, (unsigned long long)max);
            close(fd);
            free(real);
            goto done;
        }
        data = read_fd(fd, max, &n, &over, &err);
        close(fd);
        if (!data) {
            diag(s, 610, at, "%s: cannot read '%s'", who, path);
            free(real);
            goto done;
        }
        if (over) {
            diag(s, 613, at, "%s: '%s' is larger than the embed limit of %llu bytes",
                 who, path, (unsigned long long)max);
            free(data);
            free(real);
            goto done;
        }
        out->data = data;
        out->len = n;
        out->root_kind = kind;
        out->rel = rel_from(s, croot[kind], real);
        free(real);
        rc = 0;
        goto done;
    }

    if (escaped)
        diag(s, 611, at, "%s: path '%s' is outside the permitted roots", who, path);
    else
        diag(s, 610, at, "%s: file not found or unreadable: '%s'", who, path);

done:
    for (i = 0; i < ncand; i++)
        free((char *)cand[i]);
    free(cand);
    free_roots(croot, nall);
    free(all);
    return rc;
}
