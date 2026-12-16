#define _POSIX_C_SOURCE 200809L

#include "driver/paths.h"
#include "sema/fsutil.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SC_PATH_MAX 4096

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static char *abs_dup(const char *p) {
    char *r = fs_realpath(p);

    return r ? r : dup_str(p);
}

static bool dir_has(const char *dir, const char *rel) {
    char *p = fs_join(dir, rel);
    bool ok = fs_exists(p);

    free(p);
    return ok;
}

/* A toolchain root holds the prelude/std units directly, or one
   directory down in compiler/ in a source checkout. */
static char *root_from(const char *dir) {
    if (!dir || !*dir)
        return NULL;
    if (dir_has(dir, "prelude") || dir_has(dir, "std") ||
        dir_has(dir, "runtime") || dir_has(dir, "targets"))
        return abs_dup(dir);
    if (dir_has(dir, "compiler/prelude") || dir_has(dir, "compiler/std") ||
        dir_has(dir, "compiler/runtime") || dir_has(dir, "compiler/targets")) {
        char *p = fs_join(dir, "compiler");
        char *r = abs_dup(p);

        free(p);
        return r;
    }
    return NULL;
}

static char *exe_path(const char *argv0) {
    char *p = argv0 && strchr(argv0, '/') ? fs_realpath(argv0) : NULL;
#if defined(__linux__)
    char buf[SC_PATH_MAX];
    ssize_t n;

    if (p)
        return p;
    n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n > 0) {
        buf[n] = 0;
        return dup_str(buf);
    }
#endif
    return p;
}

static char *root_near_exe(const char *argv0) {
    char *exe = exe_path(argv0), *dir, *cand = NULL;
    static const char *const rel[] = {
        "", "..", "../lib/safec", "../share/safec", "../compiler"
    };
    size_t i;

    if (!exe)
        return NULL;
    dir = fs_dirname(exe);
    for (i = 0; i < sizeof rel / sizeof rel[0] && !cand; i++) {
        char *p = rel[i][0] ? fs_join(dir, rel[i]) : dup_str(dir);

        cand = root_from(p);
        free(p);
    }
    free(dir);
    free(exe);
    return cand;
}

static char *root_from_cwd(void) {
    char *cur = fs_realpath(".");
    char *cand = NULL;

    while (cur && !cand) {
        char *parent;

        cand = root_from(cur);
        parent = fs_dirname(cur);
        if (strcmp(parent, cur) == 0) {
            free(parent);
            break;
        }
        free(cur);
        cur = parent;
    }
    free(cur);
    return cand;
}

static char *find_root(const char *argv0) {
    const char *home = getenv("SAFEC_HOME");
    char *root = NULL;

    if (home && *home) {
        root = root_from(home);
        if (!root)
            root = abs_dup(home);
    }
    if (!root)
        root = root_near_exe(argv0);
    if (!root)
        root = root_from_cwd();
    return root;
}

static char *pick_dir(const char *root, const char *const *rels, size_t n,
                      const char *fallback) {
    size_t i;

    for (i = 0; i < n; i++) {
        char *p = fs_join(root, rels[i]);

        if (fs_exists(p))
            return p;
        free(p);
    }
    return fs_join(root, fallback);
}

static char *pick_rt_include(const char *root) {
    static const char *const rels[] = { "runtime/include", "include/safec", "include" };

    return pick_dir(root, rels, sizeof rels / sizeof rels[0], "runtime/include");
}

static char *pick_rt_lib(const char *root) {
    static const char *const rels[] = { "build/rt", "rt", "lib/safec", "lib" };

    return pick_dir(root, rels, sizeof rels / sizeof rels[0], "build/rt");
}

bool paths_find(const char *argv0, Paths *out) {
    char *root;

    if (!out)
        return false;
    memset(out, 0, sizeof *out);
    root = find_root(argv0);
    if (!root)
        return false;

    out->root = root;
    out->target_dir = fs_join(root, "targets");
    out->std_dir = fs_join(root, "std");
    out->prelude_dir = fs_join(root, "prelude");
    out->rt_include = pick_rt_include(root);
    out->rt_lib = pick_rt_lib(root);
    return true;
}

void paths_free(Paths *p) {
    if (!p)
        return;
    free(p->root);
    free(p->target_dir);
    free(p->std_dir);
    free(p->prelude_dir);
    free(p->rt_include);
    free(p->rt_lib);
    memset(p, 0, sizeof *p);
}

char *paths_rt_archive(const Paths *p, const char *group, const char *name) {
    size_t gn, nn = 0, cap;
    char *file, *path;

    if (!p || !p->rt_lib || !group || !*group)
        return NULL;
    gn = strlen(group);
    if (name && *name)
        nn = strlen(name);
    cap = 6 + gn + (nn ? nn + 1 : 0) + 3;
    file = xmalloc(cap);
    memcpy(file, "libsc_", 6);
    memcpy(file + 6, group, gn);
    if (nn) {
        file[6 + gn] = '_';
        memcpy(file + 7 + gn, name, nn);
    }
    memcpy(file + 6 + gn + (nn ? nn + 1 : 0), ".a", 3);

    path = fs_join(p->rt_lib, file);
    free(file);
    if (!fs_is_regular(path)) {
        free(path);
        return NULL;
    }
    return path;
}
