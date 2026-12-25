/* Content-addressed user interface cache. */
#define _POSIX_C_SOURCE 200809L

#include "cache.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ast_view.h"
#include "base/hash.h"
#include "driver/build_id.h"
#include "fsutil.h"
#include "sci_doc.h"

static void upd(Sha256 *c, const char *tag, const char *v) {
    size_t n = v ? strlen(v) : 0;

    sha256_update(c, tag, strlen(tag));
    sha256_update(c, "=", 1);
    if (n)
        sha256_update(c, v, n);
    sha256_update(c, "\n", 1);
}

static void upd_file(Sha256 *c, const char *tag, const char *path) {
    size_t n = 0;
    char *buf = path ? fs_read_all(path, &n) : NULL;
    char hex[65];

    if (!buf) {
        sha256_update(c, tag, strlen(tag));
        sha256_update(c, "=missing\n", 9);
        return;
    }
    fs_sha256_hex(buf, n, hex);
    free(buf);
    upd(c, tag, hex);
}

char *iface_cache_key(Sema *s, const Module *m) {
    Sha256 c;
    uint8_t d[32];
    char hex[65];
    char cfg[8192];
    const char *src = m ? (m->real ? m->real : m->path) : NULL;
    const char *rel = m ? (m->rel ? m->rel : (m->path ? m->path : "")) : "";
    const Node *file = m && m->unit ? m->unit->ast : NULL;

    if (!s || !m)
        return NULL;
    sha256_init(&c);
    upd(&c, "build", sc_compiler_build_id);
    snprintf(cfg, sizeof cfg, "%u", (unsigned)SC_SCI_VERSION);
    upd(&c, "sci", cfg);
    upd(&c, "rel", rel);
    upd_file(&c, "source", src);
    if (s->opts.tcfg) {
        tcfg_text(s->opts.tcfg, cfg, sizeof cfg);
        cfg[sizeof cfg - 1] = 0;
        upd(&c, "target", cfg);
    }
    upd(&c, "test_mode", s->opts.test_mode ? "1" : "0");
    for (uint32_t i = 0; i < s->opts.ncflags; i++)
        upd(&c, "ccflag", s->opts.cflags && s->opts.cflags[i] ? s->opts.cflags[i] : "");
    for (uint32_t i = 0; i < s->opts.ndefs; i++)
        upd(&c, "def", s->opts.defs && s->opts.defs[i] ? s->opts.defs[i] : "");
    for (uint32_t i = 0; i < s->opts.nundefs; i++)
        upd(&c, "undef", s->opts.undefs && s->opts.undefs[i] ? s->opts.undefs[i] : "");
    for (uint32_t i = 0; i < s->opts.nincdirs; i++)
        upd(&c, "incdir", s->opts.incdirs && s->opts.incdirs[i] ? s->opts.incdirs[i] : "");
    if (s->opts.tcfg) {
        const TargetCfg *t = s->opts.tcfg;

        for (int i = 0; i < 4; i++)
            if (t->binding_path[i] && t->binding_path[i][0])
                upd(&c, "binding", t->binding_path[i]);
    }
    /* Direct import source hashes make edits to a dependency change the key;
       the interface staleness pass still checks the full import ABI closure. */
    if (file && file->kind == NK_FILE) {
        for (uint32_t i = 0; i < file->list.n; i++) {
            const Node *n = file->list.v[i];
            const Node *p;
            const char *name;
            bool quoted;
            char *dir;
            ModSearch ms;

            if (!n || n->kind != NK_IMPORT)
                continue;
            p = import_path(n);
            if (!p)
                continue;
            if (n->aux == IMP_CINCLUDE) {
                if (p->kind == NK_STRING)
                    upd(&c, "cinclude", intern_str(s->in, p->name, NULL));
                continue;
            }
            if (p->kind == NK_STRING) {
                name = intern_str(s->in, p->name, NULL);
                quoted = true;
            } else if (p->kind == NK_BARE_PATH) {
                name = intern_str(s->in, p->name, NULL);
                quoted = false;
            } else {
                continue;
            }
            upd(&c, "import", name ? name : "");
            dir = src ? fs_dirname(src) : NULL;
            if (modules_search(s, dir, name, quoted ? 1 : 0, &ms) == 0) {
                upd_file(&c, "import_hash", ms.real ? ms.real : ms.path);
            } else {
                upd(&c, "import_hash", "missing");
            }
            free(dir);
        }
    }
    sha256_final(&c, d);
    sha256_hex(d, hex);
    return arena_strndup(s->arena, hex, strlen(hex));
}

static char *join_path(const char *a, const char *b) {
    size_t na = strlen(a), nb = strlen(b);
    char *p = xmalloc(na + nb + 2);

    memcpy(p, a, na);
    p[na] = '/';
    memcpy(p + na + 1, b, nb + 1);
    return p;
}

static void remove_tree(const char *path) {
    DIR *d = opendir(path);
    struct dirent *e;

    if (!d)
        return;
    while ((e = readdir(d)) != NULL) {
        char *p;
        struct stat st;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        p = join_path(path, e->d_name);
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode))
            remove_tree(p);
        else
            (void)unlink(p);
        free(p);
    }
    closedir(d);
    (void)rmdir(path);
}

void iface_cache_cleanup(Sema *s) {
    if (!s || !s->temp_cache_dir)
        return;
    remove_tree(s->temp_cache_dir);
    free(s->temp_cache_dir);
    s->temp_cache_dir = NULL;
}

static char *temp_root(Sema *s) {
    const char *base;
    char *tmpl;

    if (s->temp_cache_dir)
        return strdup(s->temp_cache_dir);
    base = getenv("TMPDIR");
    if (!base || !*base)
        base = "/tmp";
    tmpl = join_path(base, "craft-cache.XXXXXX");
    if (!mkdtemp(tmpl)) {
        free(tmpl);
        return NULL;
    }
    s->temp_cache_dir = tmpl;
    return strdup(s->temp_cache_dir);
}

static char *usable_root(Sema *s) {
    const char *want = s->opts.no_cache ? NULL : s->opts.cache_root;

    if (s->opts.no_cache)
        return temp_root(s);
    if (!want || !*want)
        return NULL;
    if (access(want, W_OK) != 0) {
        if (fs_mkdirs(want) != 0 || access(want, W_OK) != 0) {
            if (s->opts.build_dir && s->opts.build_dir[0])
                return join_path(s->opts.build_dir, ".craft-cache");
            return temp_root(s);
        }
    }
    (void)chmod(want, 0700);
    return strdup(want);
}

char *iface_cache_path(Sema *s, const Module *m) {
    char *key, *root, *dir, *p, *out;
    char shard[3];

    if (!s || !m)
        return NULL;
    root = usable_root(s);
    if (!root)
        return NULL;
    key = iface_cache_key(s, m);
    if (!key) {
        free(root);
        return NULL;
    }
    shard[0] = key[0];
    shard[1] = key[1];
    shard[2] = 0;
    dir = join_path(root, "interfaces");
    p = join_path(dir, shard);
    {
        size_t n = strlen(p) + 1 + strlen(key) + 8;
        out = xmalloc(n);
        snprintf(out, n, "%s/%s.crafti", p, key);
    }
    /* Ensure the directories exist eagerly; failure is handled by write as a
       build-local fallback, not a diagnostic. */
    (void)fs_mkdirs(p);
    (void)chmod(p, 0700);
    free(dir);
    free(p);
    free(root);
    return out;
}
