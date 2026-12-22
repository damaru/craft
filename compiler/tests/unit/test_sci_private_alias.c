#define _POSIX_C_SOURCE 200809L
/* ISS-130: a private `type` alias named by an exported signature must keep its
 * target across an interface round trip.
 *
 * `(hidden NAME KIND)` deliberately carries no signature, so the writer also
 * emits `(hidden-export NAME alias (sig TARGET) (cname "..."))` for such an
 * alias (sci_write_ct.c scan_sig) and the reader fills `as.alias.target` from
 * it (exports.c fill_hidden_export).  The decisive check reads a `.crafti` that
 * was WRITTEN TO DISK back in a FRESH Sema; reading the in-memory def would
 * prove nothing, which is what an earlier attempt got wrong.
 *
 * The stripped document (the alias's hidden-export records removed) is read
 * too and must still give `target == NULL`: that is the defect, and it shows
 * the record is what carries the target rather than some other path. */

#include "harness.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/prelude.h"
#include "sema/interface.h"
#include "sema/scope.h"
#include "sema/sci_doc.h"
#include "sema/fsutil.h"
#include "ct/ct.h"
#include "diag.h"
#include "strbuf.h"
#include "arena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int spit(const char *path, const char *text, size_t n) {
    FILE *f = fopen(path, "wb");
    int rc;

    if (!f)
        return -1;
    rc = fwrite(text, 1, n, f) == n ? 0 : -1;
    return fclose(f) == 0 ? rc : -1;
}

/* The module the reader resolves `(name REL X)` against: its `rel` must be the
 * one the interface recorded, and `sci_resolve_name` only searches registered
 * modules, so register it. */
static Module *mod_new(Sema *s, const char *path, const char *rel) {
    Module *m = arena_alloc(s->arena, sizeof *m);

    memset(m, 0, sizeof *m);
    m->path = path;
    m->real = path;
    m->rel = rel;
    m->root = "file";
    if (s->nmods == s->capmods) {
        uint32_t cap = s->capmods ? s->capmods * 2 : 8;

        s->mods = xrealloc(s->mods, cap * sizeof *s->mods);
        s->capmods = cap;
    }
    s->mods[s->nmods++] = m;
    return m;
}

/* The export stub for `name`, or NULL. */
static HirDef *exported(Sema *s, Exports *e, const char *name) {
    return e ? scope_member(e->defscope, intern(s->in, name, strlen(name))) : NULL;
}

/* Read `text` in a fresh Sema and return the target of the private alias
 * `name`; *found reports whether the stub exists at all. */
static HirTy *read_alias_target(const char *path, const char *text, size_t len,
                                const char *name, bool *found) {
    Sema *s = sema_new(NULL);
    Sci *sc;
    Exports *e;
    HirDef *d;
    HirTy *t = NULL;

    *found = false;
    if (!s || prelude_load(s) < 0) {
        sema_free(s);
        return NULL;
    }
    ct_install(s);
    sc = sci_read(s, path, text, len);
    if (!sc) {
        sema_free(s);
        return NULL;
    }
    e = exports_from_sci(s, mod_new(s, path, sc->unit_rel), sc);
    d = exported(s, e, name);
    if (d) {
        *found = true;
        if (d->kind == DK_ALIAS)
            t = d->as.alias.target;
    }
    sema_free(s);
    return t;
}

static const char *dep_src =
    "type Int = i32;\n"
    "type Count = Int;\n"
    "\n"
    "pub fn make_int(v: i32) -> Int { return v; }\n"
    "pub fn add(a: Count, b: Count) -> Count { return a + b; }\n"
    "\n"
    "fn helper(v: Int) -> Int { return v; }\n";

/* True for a one-line `(hidden-export NAME alias ...)` record. */
static bool line_has_alias_export(const char *line, size_t n) {
    static const char *const pre = "(hidden-export ";
    char buf[512];

    while (n && (*line == ' ' || *line == '\t')) {   /* records are indented */
        line++;
        n--;
    }
    if (n >= sizeof buf)
        return false;
    memcpy(buf, line, n);
    buf[n] = 0;
    return strncmp(buf, pre, strlen(pre)) == 0 && strstr(buf, " alias ") != NULL;
}

/* Drop every `(hidden-export NAME alias ...)` record: what the interface
 * carried before the fix. */
static char *strip_alias_exports(const char *text) {
    char *out = malloc(strlen(text) + 1);
    const char *p = text;
    size_t n = 0;

    if (!out)
        return NULL;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t linelen = eol ? (size_t)(eol - p) + 1 : strlen(p);

        if (!line_has_alias_export(p, linelen)) {
            memcpy(out + n, p, linelen);
            n += linelen;
        }
        p += linelen;
    }
    out[n] = 0;
    return out;
}

int main(void) {
    char dir[] = "/tmp/craft-sci-alias-XXXXXX";
    char src[512], sci[512];
    Sema *s;
    HirUnit *u;
    FILE *f;
    char *text;
    size_t n = 0, nstripped = 0;
    char *stripped;
    HirTy *t;
    bool found = false;
    int rc;

    CHECK(mkdtemp(dir) != NULL);
    snprintf(src, sizeof src, "%s/dep.craft", dir);
    snprintf(sci, sizeof sci, "%s/dep.crafti", dir);
    CHECK(spit(src, dep_src, strlen(dep_src)) == 0);

    /* --- write the interface from a real unit --------------------------- */
    s = sema_new(NULL);
    CHECK(prelude_load(s) >= 0);
    ct_install(s);
    u = sema_load_main(s, src);
    CHECK(u != NULL);
    if (!u) {
        sema_free(s);
        TEST_MAIN_END()
    }
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    f = fopen(sci, "wb");
    CHECK(f != NULL);
    if (f) {
        rc = sci_write(s, u, f);
        CHECK_EQ_INT(rc, 0);
        CHECK_EQ_INT(fclose(f), 0);
    }
    sema_free(s);

    text = fs_read_all(sci, &n);
    CHECK(text != NULL);
    if (!text)
        TEST_MAIN_END()
    /* Both aliases are named by a written signature; their targets are not
     * spelled out by `(hidden NAME KIND)`, so a hidden-export record is the
     * only thing that can carry them. */
    /* The cname is derived from the unit rel, which is the scratch path
     * here, so the Count record is matched on its shape only. */
    CHECK(strstr(text, "(hidden-export Int alias (sig (prim i32))") != NULL);
    CHECK(strstr(text, "(hidden-export Count alias (sig (name \"") != NULL);
    CHECK(strstr(text, " Int)) (cname \"__craft_ct_") != NULL);
    /* `helper` is private: its signature is not written, and it must not
     * drag an alias record in on its own.  Exactly one record per alias. */
    CHECK(strstr(text, "(hidden helper fn)") != NULL);
    {
        const char *p = text;
        int hits = 0;

        while ((p = strstr(p, "(hidden-export Int alias")) != NULL) {
            hits++;
            p++;
        }
        CHECK_EQ_INT(hits, 1);
    }

    /* --- the decisive check: read the written file back from disk ------- */
    {
        Sema *fresh = sema_new(NULL);
        Sci *sc;

        CHECK(fresh != NULL);
        CHECK(prelude_load(fresh) >= 0);
        ct_install(fresh);
        sc = iface_load(fresh, sci);
        CHECK(sc != NULL);
        if (sc) {
            Exports *e = exports_from_sci(fresh, mod_new(fresh, sci, sc->unit_rel), sc);
            HirDef *d = exported(fresh, e, "Int");
            HirDef *c = exported(fresh, e, "Count");

            CHECK(d != NULL);
            CHECK(c != NULL);
            if (d) {
                CHECK_EQ_INT(d->kind, DK_ALIAS);
                CHECK(d->as.alias.target != NULL);
                if (d->as.alias.target) {
                    CHECK_EQ_INT(d->as.alias.target->kind, HT_NAME);
                    CHECK(d->as.alias.target->def ==
                          prelude_prim(fresh, intern(fresh->in, "i32", 3)));
                }
            }
            if (c) {
                /* `Count = Int`: the target names the other alias stub, which
                 * must itself have kept its target. */
                CHECK_EQ_INT(c->kind, DK_ALIAS);
                CHECK(c->as.alias.target != NULL);
                if (c->as.alias.target) {
                    CHECK_EQ_INT(c->as.alias.target->kind, HT_NAME);
                    CHECK(c->as.alias.target->def == d);
                }
            }
        }
        sema_free(fresh);
    }

    /* --- the same document without the records still loses the target --- */
    stripped = strip_alias_exports(text);
    CHECK(stripped != NULL);
    if (stripped) {
        nstripped = strlen(stripped);
        CHECK(nstripped < n);
        t = read_alias_target(sci, stripped, nstripped, "Int", &found);
        CHECK(found);              /* `(hidden Int alias)` is still declared */
        CHECK(t == NULL);          /* and that record carries no target */
        free(stripped);
    }

    free(text);
    TEST_MAIN_END()
}
