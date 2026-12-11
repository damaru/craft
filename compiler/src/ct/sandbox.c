#define _POSIX_C_SOURCE 200809L

#include "embed.h"
#include <stdarg.h>


#include <stdlib.h>
#include <string.h>

#include "sema/fsutil.h"
#include "sema/sema.h"

static char *dup_path(const char *p) {
    size_t n = strlen(p) + 1;
    char *out = xmalloc(n);

    memcpy(out, p, n);
    return out;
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
        int kind;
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
        if (!fs_is_regular(real)) {
            diag(s, 612, at, "%s: '%s' is not a regular file", who, path);
            free(real);
            goto done;
        }
        sz = fs_size(real);
        if (sz < 0) {
            diag(s, 610, at, "%s: cannot read '%s'", who, path);
            free(real);
            goto done;
        }
        if ((uint64_t)sz > max) {
            diag(s, 613, at, "%s: '%s' is %lld bytes, above the embed limit of %llu",
                 who, path, sz, (unsigned long long)max);
            free(real);
            goto done;
        }
        data = fs_read_all(real, &n);
        if (!data) {
            diag(s, 610, at, "%s: cannot read '%s'", who, path);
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
