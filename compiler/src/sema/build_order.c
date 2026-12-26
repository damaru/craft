/* Unit build order and interface currency.
 *
 * `ensure_current` is the one place that decides whether an imported unit's
 * `.crafti` interface may be used. It reads the interface, runs the staleness
 * rules of `stale.c`, and, when the interface is missing or stale and source
 * is present, rebuilds the unit's dependencies first and then the unit itself
 * (Requirement 12, Q102/Q145/Q158).
 *
 * A stale or missing interface that `--no-rebuild` refuses is E404; it is
 * never used. An import cycle discovered while rebuilding is E202 and names
 * the cycle. A stale interface whose source cannot be found is an input
 * error: the function returns 2 so the driver can exit with that status.
 *
 * Return codes: 0 current (or rebuilt), 1 a diagnostic was reported, 2 an
 * input/I-O error the driver must surface as exit status 2.
 *
 * Seam: writing the rebuilt interface is `sci_write` here so the reader and
 * writer stay in one library. The command-level write path (the `--sci-dir`
 * policy and the extra configuration keys `cc`/`fp-flags`/`test`) belongs to
 * sema `cmd_compile`; until it lands, the writer records the plain
 * configuration hash and import hashes as `sci_write.c` currently emits. */

#define _POSIX_C_SOURCE 200809L

#include "interface.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ast_view.h"
#include "diag.h"
#include "fsutil.h"
#include "modules.h"
#include "resolve.h"
#include "sci_doc.h"
#include "cache.h"
#include "sema.h"
#include "strbuf.h"
#include "syntax/ast.h"

/* Rebuild recursion frame; the chain doubles as the E202 cycle text. */
typedef struct BFrame {
    const Module *m;
    struct BFrame *up;
} BFrame;

static const char *src_path(const Module *m) {
    if (!m)
        return NULL;
    return m->real ? m->real : m->path;
}

/* `foo.craft` -> `foo.crafti`; anything else gains `.crafti`. */
static char *sci_ext(const char *p) {
    size_t n = strlen(p);
    char *q;

    if (n >= 6 && strcmp(p + n - 6, ".craft") == 0) {
        q = xmalloc(n + 2);
        memcpy(q, p, n);
        q[n] = 'i';
        q[n + 1] = 0;
        return q;
    }
    if (n >= 7 && strcmp(p + n - 7, ".crafti") == 0) {
        q = xmalloc(n + 1);
        memcpy(q, p, n + 1);
        return q;
    }
    q = xmalloc(n + 8);
    memcpy(q, p, n);
    memcpy(q + n, ".crafti", 7);
    q[n + 7] = 0;
    return q;
}

/* The interface file that belongs to a module: under `--sci-dir` when one is
 * set, otherwise beside the unit's source. A module found through the
 * command line may carry an absolute `rel`; only its name is kept under
 * `--sci-dir`. */
char *iface_path_for(const Sema *s, const Module *m) {
    const char *rel;
    char *p, *q;

    if (s && s->opts.out_dir) {
        rel = m && m->rel ? m->rel : (m && m->path ? m->path : "");
        if (rel[0] == '/') {
            const char *slash = strrchr(rel, '/');

            if (slash)
                rel = slash + 1;
        }
        p = fs_join(s->opts.out_dir, rel);
        q = sci_ext(p);
        free(p);
        return q;
    }
    if (s && (s->opts.cache_root || s->opts.no_cache)) {
        q = iface_cache_path((Sema *)(void *)s, m);
        if (q)
            return q;
    }
    return sci_ext(src_path(m) ? src_path(m) : "");
}

static const char *stale_reason(int reason) {
    switch (reason) {
    case SW_VERSION: return "unknown interface version";
    case SW_MISSING: return "missing";
    case SW_SRC: return "source changed";
    case SW_IMPORT: return "imported interface changed";
    case SW_CFG: return "configuration changed";
    case SW_EMBED: return "embedded file changed";
    case SW_INCLUDE: return "include resolves differently";
    case SW_CINC: return "cinclude resolves differently";
    default: return "stale";
    }
}

static const char *cycle_label(const Module *m) {
    const char *p = m && m->rel ? m->rel : (m && m->path ? m->path : "?");
    const char *slash = strrchr(p, '/');

    return slash ? slash + 1 : p;
}

static void cycle_diag(Sema *s, const BFrame *up, const Module *m, Pos at) {
    const char **names;
    const BFrame *f;
    size_t n = 0, i;
    Sb b;

    for (f = up; f; f = f->up)
        n++;
    names = xmalloc((n + 1) * sizeof *names);
    i = n;
    for (f = up; f; f = f->up)
        names[--i] = cycle_label(f->m);
    names[n] = cycle_label(m);

    sb_init(&b);
    /* Requirement 8: `a.craft -> b.craft -> a.craft`. The frame chain may omit the
       re-entered unit, so start with `m` unless it is already first, and
       close with it unless it is already last. */
    if (n == 0 || strcmp(names[0], cycle_label(m)) != 0)
        sb_puts(&b, cycle_label(m));
    for (i = 0; i < n; i++) {
        if (sb_len(&b))
            sb_puts(&b, " -> ");
        sb_puts(&b, names[i]);
    }
    if (n == 0 || strcmp(names[n - 1], cycle_label(m)) != 0) {
        if (sb_len(&b))
            sb_puts(&b, " -> ");
        sb_puts(&b, cycle_label(m));
    }
    sema_diag(s, SEV_ERROR, 202, at, 0, "import cycle: %s", sb_str(&b));
    sb_free(&b);
    free(names);
}

/* write an interface atomically. A truncating fopen exposed a
   half-written `.crafti` to any reader running at the same time; concurrent
   `craft check` runs of a fixture that shared an imported unit saw an empty
   or partial interface and reported a missing item. The bytes now go to a
   unique temporary file in the same directory (mkstemp: a fixed
   `NAME.crafti.tmp` would itself be shared by concurrent writers and corrupt
   their temporary) and rename moves it over the target, which is atomic on
   POSIX within one filesystem. Every failure path removes the temporary
   before returning, and an unwritable directory fails at mkstemp exactly as
   fopen failed before. The mode matches what fopen with the process umask
   would have produced. Non-static so cmd_compile.c can share it without an
   edit to interface.h. */
int iface_write_atomic(Sema *s, const HirUnit *u, const char *path) {
    char *dir = fs_dirname(path);
    char *tmp;
    FILE *f;
    int fd, rc;

    (void)fs_mkdirs(dir);
    free(dir);
    tmp = xmalloc(strlen(path) + sizeof ".tmpXXXXXX");
    strcpy(tmp, path);
    strcat(tmp, ".tmpXXXXXX");
    fd = mkstemp(tmp);
    if (fd < 0) {
        free(tmp);
        return 2;
    }
    {
        mode_t um = umask(0);

        bool in_cache = s && !s->opts.out_dir &&
                        (s->opts.cache_root || s->opts.no_cache);

        (void)umask(um);
        (void)fchmod(fd, (mode_t)(in_cache ? 0600 : (0666 & ~um)));
    }
    f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        (void)unlink(tmp);
        free(tmp);
        return 2;
    }
    {
        char *mbuf = NULL;
        size_t mlen = 0;
        FILE *mf = open_memstream(&mbuf, &mlen);

        if (!mf) {
            fclose(f);
            (void)unlink(tmp);
            free(tmp);
            return 2;
        }
        rc = sci_write(s, u, mf);
        if (fclose(mf) != 0)
            rc = 1;
        if (rc == 0 && mlen && fwrite(mbuf, 1, mlen, f) != mlen)
            rc = 1;
        if (fclose(f) != 0)
            rc = 1;
        if (rc == 0 && rename(tmp, path) != 0)
            rc = 1;
        if (rc == 0)
            fs_cache_put(path, mbuf ? mbuf : "", mlen);
        else
            fs_cache_invalidate(path);
        free(mbuf);
    }
    if (rc) {
        (void)unlink(tmp);
        free(tmp);
        return 2;
    }
    free(tmp);
    return 0;
}

static int write_iface_mem(Sema *s, Module *m) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f;
    int rc;

    f = open_memstream(&buf, &len);
    if (!f)
        return 2;
    rc = sci_write(s, m->unit, f);
    if (fclose(f) != 0)
        rc = 1;
    if (rc != 0) {
        free(buf);
        return 2;
    }
    m->mem_iface = buf ? arena_strndup(s->arena, buf, len) : "";
    m->mem_iface_len = len;
    free(buf);
    m->rebuilt = true;
    m->current = true;
    return 0;
}

static int write_iface(Sema *s, Module *m, const char *path) {
    if (s->opts.no_write_iface)
        return write_iface_mem(s, m);
    if (s->opts.trace_io)
        fprintf(stderr, "craft: trace-io: write interface %s\n", path);
    if (iface_write_atomic(s, m->unit, path) != 0) {
        sema_diag(s, SEV_ERROR, 404, (Pos){ 0, 0 }, 0,
                  "cannot write interface '%s'", path);
        return 2;
    }
    /* `build` runs this during front_end for imported units; the build plan
       must still rebuild their outputs instead of seeing a freshly current
       .sci and treating the unit as already built. */
    m->rebuilt = true;
    m->current = true;
    return 0;
}

static int build_one(Sema *s, Module *m, Pos at, BFrame *up);

/* Rebuild the units this module imports before the module itself. A missing
 * dependency leaves its E200 from `modules_find` and stops the rebuild, so
 * the unit is not processed twice into duplicate diagnostics. */
static int build_deps(Sema *s, Module *m, Pos at, BFrame *frame) {
    const Node *file = m->unit ? m->unit->ast : NULL;
    uint32_t i;

    if (!file)
        return 0;
    for (i = 0; i < file->list.n; i++) {
        const Node *n = file->list.v[i];
        const Node *p;
        const char *text;
        bool quoted;
        ModFind f;
        Module *dep;
        int rc;

        if (!n || n->kind != NK_IMPORT)
            continue;
        if (n->aux == IMP_CINCLUDE)
            continue;                       /* a C header is not a unit */
        p = import_path(n);
        if (!p)
            continue;
        if (p->kind == NK_STRING) {
            text = intern_str(s->in, p->name, NULL);
            quoted = true;
        } else if (p->kind == NK_BARE_PATH) {
            const Node *file = m->unit ? m->unit->ast : NULL;
            bool is_const = false;

            /* A bare path spelled like a top-level const is the computed
               `include(CONST)` form; sema evaluates it in resolve_import. */
            for (uint32_t k = 0; file && k < file->list.n; k++) {
                const Node *it = file->list.v[k];

                if (it && it->kind == NK_CONST && it->name == p->name) {
                    is_const = true;
                    break;
                }
            }
            if (is_const)
                continue;
            text = intern_str(s->in, p->name, NULL);
            quoted = false;
        } else {
            continue;                       /* computed path: sema */
        }
        if (modules_find(s, m->unit->file, text, quoted ? 1 : 0, false, at, &f) != 0)
            return 1;
        dep = modules_load(s, &f, at);
        if (!dep || !dep->unit)
            return 1;
        if (dep->loading) {
            cycle_diag(s, frame, dep, node_pos(n));
            return 1;
        }
        rc = build_one(s, dep, node_pos(n), frame);
        if (rc)
            return rc;
    }
    return 0;
}

static int build_one(Sema *s, Module *m, Pos at, BFrame *up) {
    BFrame frame;
    Sci *sci;
    StaleWhy why;
    const char *src;
    char *ip;
    int rc;

    if (!m || m->is_c)
        return 0;

    {
        const BFrame *f;

        for (f = up; f; f = f->up)
            if (f->m == m) {
                cycle_diag(s, up, m, at);
                return 1;
            }
    }

    if (m->current)
        return 0;

    if (s->opts.no_write_iface) {
        ip = NULL;
        why.reason = SW_MISSING;
        why.what = NULL;
    } else {
        ip = iface_path_for(s, m);
        {
            Arena *saved_arena = s->arena;
            Arena *tmp = arena_new();
            bool is_stale;

            s->arena = tmp;
            sci = iface_load_header(s, ip);
            is_stale = sci_stale(s, m, sci, &why);
            s->arena = saved_arena;
            if (is_stale && why.what)
                why.what = arena_strndup(saved_arena, why.what, strlen(why.what));
            arena_free(tmp);
            if (!is_stale) {
                m->current = true;
                free(ip);
                return 0;
            }
        }
    }

    src = src_path(m);
    if (!src || !fs_is_regular(src)) {
        sema_diag(s, SEV_ERROR, 404, at, 0,
                  "cannot rebuild interface '%s': source '%s' not found",
                  ip, src ? src : "");
        free(ip);
        return 2;
    }
    if (s->opts.no_rebuild) {
        sema_diag(s, SEV_ERROR, 404, at, 0,
                  "interface '%s' is stale (%s%s%s) and --no-rebuild was given",
                  ip, stale_reason(why.reason),
                  why.what ? ": " : "", why.what ? why.what : "");
        free(ip);
        return 1;
    }

    frame.m = m;
    frame.up = up;
    rc = build_deps(s, m, at, &frame);
    if (rc) {
        free(ip);
        return rc;
    }

    if (!m->loaded) {
        if (unit_process(s, m->unit) != 0) {
            free(ip);
            return 1;
        }
        m->loaded = true;
    }
    if (!m->unit || m->unit->failed) {
        free(ip);
        return 1;
    }

    rc = write_iface(s, m, ip);
    free(ip);
    return rc;
}

int ensure_current(Sema *s, Module *m, Pos at) {
    if (!s || !m)
        return 0;
    return build_one(s, m, at, NULL);
}
