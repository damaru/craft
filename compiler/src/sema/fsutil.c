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
#include "map.h"

typedef struct CraftiBuf {
    char *data;
    size_t len;
} CraftiBuf;

static bool g_crafti_cache_on;
static Map *g_crafti_cache;
static bool g_crafti_atexit;

static bool is_cached_path(const char *path) {
    size_t n;

    if (!path)
        return false;
    n = strlen(path);
    return (n >= 7 && strcmp(path + n - 7, ".crafti") == 0) ||
           (n >= 6 && strcmp(path + n - 6, ".craft") == 0);
}

static char *fs_strdup_local(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

void fs_cache_clear(void) {
    size_t it = 0;
    const void *k = NULL;
    void *v = NULL;

    if (!g_crafti_cache)
        return;
    while (map_next(g_crafti_cache, &it, &k, &v)) {
        CraftiBuf *cb = (CraftiBuf *)v;

        free((void *)k);
        if (cb) {
            free(cb->data);
            free(cb);
        }
    }
    map_free(g_crafti_cache);
    g_crafti_cache = NULL;
}

void fs_cache_enable(bool on) {
    g_crafti_cache_on = on;
    if (!on)
        fs_cache_clear();
}

void fs_cache_invalidate(const char *path) {
    CraftiBuf *cb;
    size_t it = 0;
    const void *k = NULL;
    void *v = NULL;

    if (!path || !g_crafti_cache)
        return;
    while (map_next(g_crafti_cache, &it, &k, &v)) {
        if (strcmp((const char *)k, path) == 0) {
            cb = (CraftiBuf *)v;
            map_del(g_crafti_cache, k);
            free((void *)k);
            if (cb) {
                free(cb->data);
                free(cb);
            }
            return;
        }
    }
}

void fs_cache_put(const char *path, const char *buf, size_t len) {
    CraftiBuf *cb;

    if (!g_crafti_cache_on || !is_cached_path(path) || !buf)
        return;
    fs_cache_invalidate(path);
    if (!g_crafti_cache) {
        g_crafti_cache = map_new_str();
        if (!g_crafti_atexit) {
            atexit(fs_cache_clear);
            g_crafti_atexit = true;
        }
    }
    cb = xmalloc(sizeof *cb);
    cb->data = xmalloc(len + 1);
    if (len)
        memcpy(cb->data, buf, len);
    cb->data[len] = '\0';
    cb->len = len;
    map_put(g_crafti_cache, fs_strdup_local(path), cb);
}

char *fs_read_all(const char *path, size_t *len) {
    FILE *f;
    struct stat st;
    long n;
    char *buf;

    if (g_crafti_cache_on && g_crafti_cache && is_cached_path(path)) {
        CraftiBuf *cb = (CraftiBuf *)map_get(g_crafti_cache, path);

        if (cb) {
            buf = xmalloc(cb->len + 1);
            if (cb->len)
                memcpy(buf, cb->data, cb->len);
            buf[cb->len] = '\0';
            if (len)
                *len = cb->len;
            return buf;
        }
    }

    f = fopen(path, "rb");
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
    if (g_crafti_cache_on && is_cached_path(path))
        fs_cache_put(path, buf, (size_t)n);
    return buf;
}

static Map *g_rp_cache;

static void rp_cache_free(void) {
    size_t it = 0;
    const void *k = NULL;
    void *v = NULL;

    if (!g_rp_cache)
        return;
    while (map_next(g_rp_cache, &it, &k, &v)) {
        free((void *)k);
        free(v);
    }
    map_free(g_rp_cache);
    g_rp_cache = NULL;
}

static char *fs_strdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

char *fs_realpath(const char *path) {
    char *r;

    if (!path)
        return NULL;
    if (path[0] == '/' && g_rp_cache) {
        const char *hit = map_get(g_rp_cache, path);

        if (hit)
            return fs_strdup(hit);
    }
    r = realpath(path, NULL);
    if (!r)
        return NULL;
    if (path[0] == '/') {
        if (!g_rp_cache) {
            g_rp_cache = map_new_str();
            atexit(rp_cache_free);
        }
        map_put(g_rp_cache, fs_strdup(path), fs_strdup(r));
    }
    return r;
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
