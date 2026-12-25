#define _POSIX_C_SOURCE 200809L

#include "cmd_sema.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "driver/build_id.h"
#include "sema/fsutil.h"
#include "sema/sci_sections.h"

static int remove_tree(const char *path) {
    DIR *d = opendir(path);
    struct dirent *e;

    if (!d)
        return 0;
    while ((e = readdir(d)) != NULL) {
        char *p;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        {
            size_t n = strlen(path) + strlen(e->d_name) + 2;
            p = xmalloc(n);
            snprintf(p, n, "%s/%s", path, e->d_name);
        }
        {
            struct stat st;

            if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode))
                (void)remove_tree(p);
            else
                (void)unlink(p);
        }
        free(p);
    }
    closedir(d);
    return rmdir(path);
}

static int cache_clean(const char *root) {
    static const char *const parts[] = { "interfaces", "locks", "tmp" };
    char *p;

    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        size_t n = strlen(root) + strlen(parts[i]) + 2;
        p = xmalloc(n);
        snprintf(p, n, "%s/%s", root, parts[i]);
        (void)remove_tree(p);
        free(p);
    }
    return 0;
}

static bool valid_entry(const char *path) {
    size_t n = 0;
    char *buf = fs_read_all(path, &n);
    bool ok = false;

    if (buf) {
        size_t vlen = strlen(SCI_VERSION_LINE);
        char want[160];
        int wn = snprintf(want, sizeof want, "(build \"%s\")\n",
                          sc_compiler_build_id);

        if (wn > 0 && (size_t)wn < sizeof want &&
            n >= vlen + 1 + (size_t)wn &&
            memcmp(buf, SCI_VERSION_LINE, vlen) == 0 &&
            buf[vlen] == '\n' &&
            memcmp(buf + vlen + 1, want, (size_t)wn) == 0)
            ok = true;
        free(buf);
    }
    return ok;
}

static void verify_dir(const char *dir, int *kept, int *removed) {
    DIR *d = opendir(dir);
    struct dirent *e;

    if (!d)
        return;
    while ((e = readdir(d)) != NULL) {
        char *p;
        struct stat st;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        {
            size_t n = strlen(dir) + strlen(e->d_name) + 2;
            p = xmalloc(n);
            snprintf(p, n, "%s/%s", dir, e->d_name);
        }
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode)) {
            verify_dir(p, kept, removed);
        } else {
            size_t n = strlen(p);
            if (n >= 7 && strcmp(p + n - 7, ".crafti") == 0) {
                if (valid_entry(p)) {
                    (*kept)++;
                } else {
                    (void)unlink(p);
                    (*removed)++;
                }
            }
        }
        free(p);
    }
    closedir(d);
}

int cmd_cache(Session *s) {
    const Options *o = s ? s->opt : NULL;
    const char *sub = o && o->nfiles ? o->files[0] : NULL;
    char *root;

    if (!o || !sub || (strcmp(sub, "clean") != 0 && strcmp(sub, "verify") != 0)) {
        fprintf(stderr, "craft: error: usage: craft cache clean|verify\n");
        return 2;
    }
    if (!o->cache_dir || !o->cache_dir[0]) {
        fprintf(stderr, "craft: error: cache: no cache directory\n");
        return 2;
    }
    root = strdup(o->cache_dir);
    if (!root)
        return 2;
    if (strcmp(sub, "clean") == 0) {
        (void)cache_clean(root);
        free(root);
        return 0;
    } else {
        char *dir;
        size_t n = strlen(root) + 12;
        int kept = 0, removed = 0;

        dir = xmalloc(n);
        snprintf(dir, n, "%s/interfaces", root);
        verify_dir(dir, &kept, &removed);
        printf("cache verify: %d kept, %d removed\n", kept, removed);
        free(dir);
        free(root);
        return 0;
    }
}
