#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "fsutil.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "hash.h"

char *fs_read_all(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    struct stat st;
    long n;
    char *buf;

    if (!f)
        return NULL;
    /* A directory (or other non-regular file) can be opened with fopen and
       may report a huge/negative ftell position; reject it before sizing the
       buffer. */
    if (fstat(fileno(f), &st) != 0 || !S_ISREG(st.st_mode)) {
        fclose(f);
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    n = ftell(f);
    if (n < 0 || (unsigned long long)n > (unsigned long long)SIZE_MAX - 1) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    buf = xmalloc((size_t)n + 1);
    if (n && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    buf[n] = 0;
    fclose(f);
    if (len)
        *len = (size_t)n;
    return buf;
}

char *fs_realpath(const char *path) {
    char *r = realpath(path, NULL);

    if (r)
        return r;
    return NULL;
}

char *fs_join(const char *a, const char *b) {
    size_t na = strlen(a), nb = strlen(b);
    char *out = xmalloc(na + nb + 2);

    memcpy(out, a, na);
    if (na && a[na - 1] != '/')
        out[na++] = '/';
    memcpy(out + na, b, nb + 1);
    return out;
}

char *fs_dirname(const char *path) {
    const char *slash = strrchr(path, '/');
    char *out;

    if (!slash) {
        char *dot = xmalloc(2);

        strcpy(dot, ".");
        return dot;
    }
    if (slash == path)
        return strcpy(xmalloc(2), "/");
    out = xmalloc((size_t)(slash - path) + 1);
    memcpy(out, path, (size_t)(slash - path));
    out[slash - path] = 0;
    return out;
}

bool fs_is_regular(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

long long fs_size(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 ? (long long)st.st_size : -1;
}

long long fs_mtime(const char *path) {
    struct stat st;

    return stat(path, &st) == 0 ? (long long)st.st_mtime : -1;
}

int fs_mkdirs(const char *path) {
    char *copy = xmalloc(strlen(path) + 1);
    size_t i;

    strcpy(copy, path);
    for (i = 1; copy[i]; i++) {
        if (copy[i] != '/')
            continue;
        copy[i] = 0;
        if (mkdir(copy, 0755) != 0 && errno != EEXIST) {
            free(copy);
            return -1;
        }
        copy[i] = '/';
    }
    if (mkdir(copy, 0755) != 0 && errno != EEXIST) {
        free(copy);
        return -1;
    }
    free(copy);
    return 0;
}

bool fs_exists(const char *path) {
    return access(path, F_OK) == 0;
}

void fs_sha256_hex(const void *p, size_t n, char out[65]) {
    Sha256 c;
    uint8_t digest[32];

    sha256_init(&c);
    sha256_update(&c, p ? p : "", n);
    sha256_final(&c, digest);
    sha256_hex(digest, out);
}
