#define _POSIX_C_SOURCE 200809L

#include "base/codes.h"
#include "driver/target.h"
#include "sema/fsutil.h"

#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static void free_vec(char **v, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++)
        free(v[i]);
    free(v);
}

static char *preset_path(const Paths *p, const char *name) {
    const char *dir = p && p->target_dir ? p->target_dir : "targets";
    size_t n = strlen(name);
    bool has_ext = n >= 7 && strcmp(name + n - 7, ".target") == 0;
    char *base, *path;

    if (has_ext)
        return fs_join(dir, name);
    base = xmalloc(n + 8);
    memcpy(base, name, n);
    memcpy(base + n, ".target", 8);
    path = fs_join(dir, base);
    free(base);
    return path;
}

static const char *host_name(void) {
    struct utsname u;

    if (uname(&u) != 0 || strcmp(u.sysname, "Linux") != 0)
        return "host";
    if (strcmp(u.machine, "x86_64") == 0 || strcmp(u.machine, "amd64") == 0)
        return "linux-x86_64";
    if (strcmp(u.machine, "aarch64") == 0 || strcmp(u.machine, "arm64") == 0)
        return "linux-aarch64";
    return "host";
}

bool target_load(const Paths *p, const char *name_or_path, TargetCfg *out, Diags *d) {
    char *path = NULL, *text;
    size_t n = 0;
    bool ok;

    tcfg_host(out);
    if (!name_or_path) {
        out->name = dup_str(host_name());
        return true;
    }

    path = strchr(name_or_path, '/') ? dup_str(name_or_path)
                                     : preset_path(p, name_or_path);
    text = fs_read_all(path, &n);
    if (!text) {
        diag_add(d, SEV_ERROR, E_404, (Pos){0, 0},
                 "cannot read target '%s'", path);
        free(path);
        target_free(out);
        return false;
    }
    ok = target_parse_text(text, n, path, out, d);
    free(text);
    if (!ok) {
        free(path);
        target_free(out);
        return false;
    }
    free(out->name);
    out->name = dup_str(strchr(name_or_path, '/') ? path : name_or_path);
    free(path);
    return true;
}

void target_free(TargetCfg *c) {
    int i;

    if (!c)
        return;
    free(c->name);
    for (i = 0; i < 4; i++)
        free(c->binding_path[i]);
    free_vec(c->cflags, c->ncflags);
    free_vec(c->link, c->nlink);
    free_vec(c->features, c->nfeatures);
    memset(c, 0, sizeof *c);
}
