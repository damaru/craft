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
#include "sci_doc.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "driver/target.h"
#include "fsutil.h"
#include "hash.h"
#include "syntax/ast.h"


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
 * flags at the unit's mode and the test-mode flag.  `sci_write.c` calls this
 * with the unit's mode so the writer and the staleness rule hash the same
 * three keys. */
uint32_t sci_config_extras(Sema *s, int fp_mode, CfgKV kv[3], Sb *cc, Sb *fp) {
    const char *const *fl;
    size_t nf = 0;

    sb_init(cc);
    target_cc_canon(cc_info_of(s), cc);
    fl = cc_fp_flags(cc_info_of(s), &nf);
    sb_init(fp);
    cc_canon_fp(fp, fp_mode, fl, nf);
    kv[0].k = "cc";
    kv[0].v = sb_str(cc);
    kv[1].k = "fp-flags";
    kv[1].v = sb_str(fp);
    kv[2].k = "test";
    kv[2].v = s->opts.test_mode ? "yes" : "no";
    return 3;
}

/* The floating-point mode is a file pragma (`pragma(fp(NAME))`), and
 * `pragma_file` records it on `unit->fp_mode` only while the unit is
 * processed.  `sci_stale` runs *before* that (`ensure_current` reads the
 * interface first), so `unit->fp_mode` is still the default there and hashing
 * it made every unit with an `fp` pragma permanently stale (SW_CFG for ever,
 * E404 under --no-rebuild).  The parsed file is available to this check, and
 * the pragma is the whole input, so the mode is read from it directly — the
 * same value `pragma_file` sets later. */
static int fp_mode_of_unit(Sema *s, const HirUnit *u) {
    const Node *file = u ? u->ast : NULL;
    int mode = FPM_STRICT;

    if (!s || !file)
        return mode;
    for (uint32_t i = 0; i < file->list.n; i++) {
        const Node *p = file->list.v[i], *call, *arg;
        const char *nm, *val;

        if (!p || p->kind != NK_PRAGMA)
            continue;
        /* `pragma(fp(NAME))` puts the name on the call inside the pragma
         * (`pragma_name` recovers it that way); a bare `pragma(fp)` keeps it
         * on the node and has no argument, which `pragma_file` rejects. */
        call = (p->list.n == 1 && p->list.v[0] && p->list.v[0]->kind == NK_CALL)
                   ? p->list.v[0] : NULL;
        if (call) {
            const Node *callee = call->a;

            nm = (callee && callee->kind == NK_IDENT)
                     ? intern_str(s->in, callee->name, NULL) : NULL;
        } else {
            nm = p->name ? intern_str(s->in, p->name, NULL) : NULL;
        }
        if (!nm || strcmp(nm, "fp") != 0 || !call || call->list.n != 1)
            continue;
        arg = call->list.v[0];
        if (!arg || (arg->kind != NK_IDENT && arg->kind != NK_STRING &&
                     arg->kind != NK_BARE_PATH))
            continue;
        val = intern_str(s->in, arg->name, NULL);
        if (!val)
            continue;
        if (strcmp(val, "strict") == 0)
            mode = FPM_STRICT;
        else if (strcmp(val, "contract") == 0)
            mode = FPM_CONTRACT;
        else if (strcmp(val, "reassoc") == 0)
            mode = FPM_REASSOC;
    }
    return mode;
}

static bool cfg_stale(Sema *s, const Module *m, const Sci *sci, StaleWhy *w) {
    CfgKV kv[3];
    Sb cc, fp;
    char cur[65];
    int mode = fp_mode_of_unit(s, m ? m->unit : NULL);

    if (!s->opts.tcfg)
        return false;
    if (!sci->config_hash[0]) {
        why_set(s, w, SW_CFG, "config");
        return true;
    }
    (void)sci_config_extras(s, mode, kv, &cc, &fp);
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
        /* A header outside every SafeC search root is one only the C compiler
         * resolves (`cinc_rec` writes it as root `cc`).  This compiler never
         * opens it, so there is no hash to re-check; its identity reaches the
         * interface through the configuration hash's `cc` key, and the
         * declarations the include contributes come from the prelude table,
         * not from the header.  Requiring a SafeC-path hit here made every
         * unit with a system `cinclude` stale for ever. */
        if (r->root_kind < 0)
            continue;
        p = search_path(s, m, r->name, r->quoted, &root);
        bad = !p || r->root_kind != root_kind(root) || !r->sha[0] ||
              !hash_file(p, h) || strcmp(h, r->sha) != 0;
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
    if (cfg_stale(s, m, sci, why))
        return true;
    if (embeds_stale(s, m, sci, why))
        return true;
    if (includes_stale(s, m, sci, why))
        return true;
    if (cincs_stale(s, m, sci, why))
        return true;
    return false;
}
