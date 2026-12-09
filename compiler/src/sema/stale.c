/* Interface staleness (Requirement 12, Q102/Q145/Q158).

   `sci_stale` compares what an interface recorded at the time it was written
   with what the current source tree, the current configuration and the
   current filesystem say.  The first rule that fires names the reason; no
   rebuild decision is made here (that is `build_order.c: ensure_current`).

   Rules and their reason:
     SW_VERSION  the `(sci N)` version is unknown or not this compiler's
     SW_MISSING  there is no interface to trust
     SW_SRC      the unit's source hash changed
     SW_IMPORT   an imported interface's hash changed or is gone
     SW_CFG      the configuration hash (target + cc + fp + test) changed
     SW_EMBED    an embedded file moved root, path or content, or is gone
     SW_INCLUDE  a source `include` resolves through a different root
     SW_CINC     a `cinclude` resolves to a different file or header hash
*/

#include "sci_int.h"
#include "cinclude.h"
#include "interface.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "driver/target.h"
#include "fsutil.h"
#include "hash.h"

/* The interface format version this compiler understands.  A `(sci N)` line
   with any other N makes the interface stale (Q189). */
#define SC_SCI_VERSION 2u

/* Why `sci_stale` found an interface stale (Requirement 12), in test order.
   The numbers are stable: build plans report them. */
enum { SW_NONE = 0, SW_SRC, SW_IMPORT, SW_CFG, SW_EMBED, SW_INCLUDE, SW_CINC,
       SW_MISSING, SW_VERSION };

/* The parsed-interface records this file reads.  `Sci` is opaque in
   `interface.h`; `sci_read.c` builds this layout and the two must agree on
   the shared contract (documented here because the public header keeps the
   type incomplete).  All pointers live in the owning `Sema` arena. */
typedef struct SciImport {
    const char *name;       /* import path as written */
    const char *root;       /* recorded search root: "file" | "include" | "std" */
    const char *rel;        /* recorded path relative to that root */
    const char *sci_path;   /* in-memory path of the imported interface, or NULL */
    char sci_hash[65];      /* recorded hash of that interface */
    bool quoted;            /* quoted or bare search form */
} SciImport;

typedef struct SciEmbed { const char *rel; int root_kind; uint64_t len; char sha[65]; } SciEmbed;

struct Sci {
    SexpDoc *doc;
    bool version_known;
    uint32_t version;
    const char *unit_rel;           /* the unit's display path */
    char source_hash[65];           /* recorded hash of the unit's source */
    char config_hash[65];           /* recorded configuration hash */
    CfgKV *cfgkv; uint32_t ncfgkv;  /* recorded extra configuration keys */
    SciImport *imports; uint32_t nimports;
    SciEmbed *embeds; uint32_t nembeds;
    CincRec *cincs; uint32_t ncincs;
};

static const char *src_path(const Module *m) {
    if (!m)
        return NULL;
    return m->real ? m->real : m->path;
}

static char *dupstr(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static void why_set(Sema *s, StaleWhy *w, int reason, const char *what) {
    if (!w)
        return;
    w->reason = reason;
    w->what = NULL;
    if (!what)
        return;
    if (s && s->arena)
        w->what = arena_strndup(s->arena, what, strlen(what));
    else
        w->what = dupstr(what);
}

static void why_fmt(Sema *s, StaleWhy *w, int reason, const char *fmt, ...) {
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    why_set(s, w, reason, buf);
}

/* SHA-256 of a whole file; false when it cannot be read. */
static bool hash_file(const char *path, char out[65]) {
    size_t n = 0;
    char *buf;

    if (!path)
        return false;
    buf = fs_read_all(path, &n);
    if (!buf)
        return false;
    fs_sha256_hex(buf, n, out);
    free(buf);
    return true;
}

/* The imported interface path recorded by the reader.  When it is absent,
   derive it beside the imported source, which is the conventional layout. */
static char *iface_path(const Module *m, const SciImport *im) {
    const char *base, *rel;
    char *dir, *p;
    size_t n;

    if (im->sci_path)
        return dupstr(im->sci_path);
    base = src_path(m);
    rel = im->rel ? im->rel : im->name;
    if (!base || !rel)
        return NULL;
    dir = fs_dirname(base);
    p = fs_join(dir, rel);
    free(dir);
    n = strlen(p);
    if (n >= 3 && strcmp(p + n - 3, ".sc") == 0) {
        char *q = xmalloc(n + 2);

        memcpy(q, p, n);
        q[n] = 'i';                                  /* .sc -> .sci */
        q[n + 1] = 0;
        free(p);
        return q;
    }
    return p;
}

/* Re-run the source search order of §3.3: the unit directory for the quoted
   form, then -I, then the std directory.  Returns the first regular file. */
static char *search_path(Sema *s, const Module *m, const char *name, bool quoted,
                         const char **root) {
    const char *base;
    char *dir, *p;
    uint32_t i;

    if (root)
        *root = NULL;
    if (!s || !name)
        return NULL;
    if (quoted && (base = src_path(m)) != NULL) {
        dir = fs_dirname(base);
        p = fs_join(dir, name);
        free(dir);
        if (fs_is_regular(p)) {
            if (root)
                *root = "file";
            return p;
        }
        free(p);
    }
    for (i = 0; i < s->opts.nincdirs; i++) {
        if (!s->opts.incdirs[i])
            continue;
        p = fs_join(s->opts.incdirs[i], name);
        if (fs_is_regular(p)) {
            if (root)
                *root = "include";
            return p;
        }
        free(p);
    }
    if (s->opts.std_dir) {
        p = fs_join(s->opts.std_dir, name);
        if (fs_is_regular(p)) {
            if (root)
                *root = "std";
            return p;
        }
        free(p);
    }
    return NULL;
}

static int root_kind(const char *root) {
    if (!root)
        return -1;
    if (strcmp(root, "file") == 0)
        return 0;
    if (strcmp(root, "include") == 0)
        return 1;
    if (strcmp(root, "std") == 0)
        return 2;
    return -1;
}

static bool source_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    const char *src = src_path(m);
    char h[65];

    if (!sci->source_hash[0]) {
        why_set(s, w, SW_SRC, src ? src : "source");
        return true;
    }
    if (!src || !hash_file(src, h))
        return false;                                /* unreadable: build_order decides */
    if (strcmp(h, sci->source_hash) != 0) {
        why_set(s, w, SW_SRC, src);
        return true;
    }
    return false;
}

static bool imports_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    uint32_t i;

    for (i = 0; i < sci->nimports; i++) {
        const SciImport *im = &sci->imports[i];
        const char *label = im->rel ? im->rel : (im->name ? im->name : "import");
        char h[65];
        char *p = iface_path(m, im);
        bool bad = false;

        if (!p || !im->sci_hash[0] || !hash_file(p, h) || strcmp(h, im->sci_hash) != 0)
            bad = true;
        free(p);
        if (bad) {
            why_set(s, w, SW_IMPORT, label);
            return true;
        }
    }
    return false;
}

/* SemaOpts stores `const struct CcInfo *` (an opaque forward declaration in
   sema.h) while the driver owns the concrete typedef; they name the same
   object, so the one cast bridges the two declarations. */
static const CcInfo *cc_info_of(const Sema *s) {
    return (const CcInfo *)(const void *)s->opts.cc_info;
}

/* The current extra hash inputs: the C compiler identity, its floating-point
   flags and the test-mode flag.  cmd_compile passes the same keys to
   iface_config_hash when it writes an interface. */
static uint32_t curr_extras(Sema *s, CfgKV kv[3], Sb *cc, Sb *fp) {
    const char *const *fl;
    size_t nf = 0;

    sb_init(cc);
    target_cc_canon(cc_info_of(s), cc);
    fl = cc_fp_flags(cc_info_of(s), &nf);
    sb_init(fp);
    cc_canon_fp(fp, FPM_STRICT, fl, nf);
    kv[0].k = "cc";
    kv[0].v = sb_str(cc);
    kv[1].k = "fp-flags";
    kv[1].v = sb_str(fp);
    kv[2].k = "test";
    kv[2].v = s->opts.test_mode ? "yes" : "no";
    return 3;
}

static bool cfg_stale(Sema *s, const Sci *sci, StaleWhy *w) {
    CfgKV kv[3];
    Sb cc, fp;
    char cur[65];

    if (!s->opts.tcfg)
        return false;
    if (!sci->config_hash[0]) {
        why_set(s, w, SW_CFG, "config");
        return true;
    }
    curr_extras(s, kv, &cc, &fp);
    iface_config_hash(s->opts.tcfg, kv, 3, cur);
    sb_free(&cc);
    sb_free(&fp);
    if (strcmp(cur, sci->config_hash) != 0) {
        why_set(s, w, SW_CFG, "config");
        return true;
    }
    return false;
}

static char *embed_root(Sema *s, const Module *m, int idx) {
    const char *base;

    if (idx == 0) {
        base = src_path(m);
        return base ? fs_dirname(base) : NULL;
    }
    idx--;
    if (s && idx >= 0 && (uint32_t)idx < s->opts.nincdirs) {
        const char *d = s->opts.incdirs[idx];

        return d ? dupstr(d) : NULL;
    }
    if (s)
        idx -= (int)s->opts.nincdirs;
    if (s && idx >= 0 && (uint32_t)idx < s->opts.nembed_allow) {
        const char *d = s->opts.embed_allow[idx];

        return d ? dupstr(d) : NULL;
    }
    return NULL;
}

static bool embeds_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    uint32_t i;

    for (i = 0; i < sci->nembeds; i++) {
        const SciEmbed *e = &sci->embeds[i];
        const char *label = e->rel ? e->rel : "embed";
        char *dir = embed_root(s, m, e->root_kind);
        char h[65];
        bool ok = false;

        if (dir) {
            char *p = fs_join(dir, e->rel ? e->rel : "");

            free(dir);
            if (fs_is_regular(p) && (uint64_t)fs_size(p) == e->len && hash_file(p, h) &&
                strcmp(h, e->sha) == 0)
                ok = true;
            free(p);
        }
        if (!ok) {
            why_set(s, w, SW_EMBED, label);
            return true;
        }
    }
    return false;
}

static bool includes_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    uint32_t i;

    for (i = 0; i < sci->nimports; i++) {
        const SciImport *im = &sci->imports[i];
        const char *name = im->name ? im->name : im->rel;
        const char *root = NULL;
        char *p = search_path(s, m, name, im->quoted, &root);
        bool bad = !p || root_kind(root) < 0 || root_kind(root) != root_kind(im->root);

        free(p);
        if (bad) {
            why_set(s, w, SW_INCLUDE,
                    im->rel ? im->rel : (name ? name : "include"));
            return true;
        }
    }
    return false;
}

static bool cincs_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    uint32_t i;

    for (i = 0; i < sci->ncincs; i++) {
        const CincRec *r = &sci->cincs[i];
        const char *root = NULL;
        char *p;
        char h[65];
        bool bad;

        if (!r->name) {
            why_set(s, w, SW_CINC, "cinclude");
            return true;
        }
        p = search_path(s, m, r->name, r->quoted, &root);
        bad = !p || r->root_kind != root_kind(root) || !hash_file(p, h) ||
              strcmp(h, r->sha) != 0;
        free(p);
        if (bad) {
            why_set(s, w, SW_CINC, r->name);
            return true;
        }
    }
    return false;
}

bool sci_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *why) {
    StaleWhy local;

    if (!why)
        why = &local;
    why->reason = SW_NONE;
    why->what = NULL;

    if (!sci) {
        why_set(s, why, SW_MISSING, m ? (m->rel ? m->rel : m->path) : "interface");
        return true;
    }
    if (!sci->version_known || sci->version != SC_SCI_VERSION) {
        why_fmt(s, why, SW_VERSION, "%u", sci->version);
        return true;
    }
    if (source_stale(s, m, sci, why))
        return true;
    if (imports_stale(s, m, sci, why))
        return true;
    if (cfg_stale(s, sci, why))
        return true;
    if (embeds_stale(s, m, sci, why))
        return true;
    if (includes_stale(s, m, sci, why))
        return true;
    if (cincs_stale(s, m, sci, why))
        return true;
    return false;
}
