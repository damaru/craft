#include "tools/text.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

char *tool_read_file(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t cap = 0, n = 0;

    if (!f)
        return NULL;
    for (;;) {
        size_t got;

        if (n == cap) {
            cap = cap ? cap * 2 : 8192;
            buf = xrealloc(buf, cap + 1);
        }
        got = fread(buf + n, 1, cap - n, f);
        n += got;
        if (got == 0)
            break;
    }
    if (ferror(f)) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    if (!buf)
        buf = xmalloc(1);
    buf[n] = '\0';
    if (len)
        *len = n;
    return buf;
}

bool tool_is_craft_path(const char *path) {
    size_t n;

    if (!path)
        return false;
    n = strlen(path);
    return n >= 6 && strcmp(path + n - 6, ".craft") == 0;
}

static void list_push(char ***v, size_t *n, size_t *cap, char *p) {
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 16;
        *v = xrealloc(*v, *cap * sizeof **v);
    }
    (*v)[(*n)++] = p;
}

static int cmp_strp(const void *a, const void *b) {
    const char *sa = *(char *const *)a;
    const char *sb = *(char *const *)b;

    return strcmp(sa, sb);
}

static void collect_dir(const char *dir, char ***v, size_t *n, size_t *cap) {
    DIR *d = opendir(dir);
    struct dirent *de;

    if (!d)
        return;
    while ((de = readdir(d)) != NULL) {
        char *p;
        struct stat st;
        size_t a, b;

        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        if (de->d_name[0] == '.' && strcmp(de->d_name, ".craft") != 0)
            continue;
        if (strcmp(de->d_name, "build") == 0 || strcmp(de->d_name, ".git") == 0)
            continue;
        a = strlen(dir);
        b = strlen(de->d_name);
        p = xmalloc(a + b + 2);
        memcpy(p, dir, a);
        if (a && dir[a - 1] != '/')
            p[a++] = '/';
        memcpy(p + a, de->d_name, b + 1);
        if (stat(p, &st) == 0 && S_ISDIR(st.st_mode)) {
            collect_dir(p, v, n, cap);
            free(p);
        } else if (stat(p, &st) == 0 && S_ISREG(st.st_mode) &&
                   tool_is_craft_path(p)) {
            list_push(v, n, cap, p);
        } else {
            free(p);
        }
    }
    closedir(d);
}

char **tool_collect_craft(const char **paths, size_t npaths, size_t *n) {
    char **v = NULL;
    size_t len = 0, cap = 0, i;

    if (npaths == 0) {
        collect_dir(".", &v, &len, &cap);
    }
    for (i = 0; i < npaths; i++) {
        const char *p = paths[i];
        struct stat st;

        if (!p)
            continue;
        if (stat(p, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode)) {
            collect_dir(p, &v, &len, &cap);
        } else if (S_ISREG(st.st_mode) && tool_is_craft_path(p)) {
            char *cp = xmalloc(strlen(p) + 1);

            strcpy(cp, p);
            list_push(&v, &len, &cap, cp);
        }
    }
    if (len > 1)
        qsort(v, len, sizeof *v, cmp_strp);
    *n = len;
    return v;
}

void tool_free_list(char **v, size_t n) {
    size_t i;

    for (i = 0; i < n; i++)
        free(v[i]);
    free(v);
}

int tool_mkdirs(const char *path) {
    char *copy;
    size_t n, i;

    if (!path || !path[0])
        return 0;
    copy = xmalloc(strlen(path) + 1);
    strcpy(copy, path);
    n = strlen(copy);
    while (n > 1 && copy[n - 1] == '/')
        copy[--n] = '\0';
    for (i = 1; i <= n; i++) {
        if (copy[i] == '/' || copy[i] == '\0') {
            char save = copy[i];

            copy[i] = '\0';
            if (copy[0] && mkdir(copy, 0777) != 0 && errno != EEXIST) {
                if (i < n + 1) {
                    free(copy);
                    return -1;
                }
            }
            copy[i] = save;
        }
    }
    free(copy);
    return 0;
}

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

char *tool_uri_to_path(const char *uri) {
    const char *p;
    char *out;
    size_t n = 0;

    if (!uri)
        return NULL;
    if (strncmp(uri, "file://", 7) == 0)
        p = uri + 7;
    else if (strncmp(uri, "file:", 5) == 0)
        p = uri + 5;
    else
        return NULL;
    if (strncmp(p, "localhost/", 10) == 0)
        p += 9;
    out = xmalloc(strlen(p) + 1);
    while (*p) {
        if (*p == '%' && hexval(p[1]) >= 0 && hexval(p[2]) >= 0) {
            out[n++] = (char)((hexval(p[1]) << 4) | hexval(p[2]));
            p += 3;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
    return out;
}

char *tool_path_to_uri(const char *path) {
    const char *p = path ? path : "";
    size_t n = strlen(p), cap = n * 3 + 16, o = 0, i;
    char *out = xmalloc(cap);

    memcpy(out, "file://", 7);
    o = 7;
    if (p[0] != '/')
        out[o++] = '/';
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)p[i];

        if (isalnum(c) || c == '/' || c == '-' || c == '_' || c == '.' || c == '~') {
            out[o++] = (char)c;
        } else {
            static const char *hx = "0123456789ABCDEF";
            out[o++] = '%';
            out[o++] = hx[c >> 4];
            out[o++] = hx[c & 15];
        }
    }
    out[o] = '\0';
    return out;
}
