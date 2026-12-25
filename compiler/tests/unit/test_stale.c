#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include "base/strbuf.h"
#include "driver/build_id.h"
#include "driver/target.h"
#include "sema/fsutil.h"
#include "sema/sci_doc.h"
#include "sema/sci_int.h"
#include "sema/sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Fx {
    char dir[64];
    char *src, *dep, *depsci, *data, *hdr, *inc, *incdep;
} Fx;

static void putfile(const char *p, const char *s) {
    FILE *f = fopen(p, "wb");

    CHECK(f != NULL);
    if (!f)
        return;
    fputs(s, f);
    fclose(f);
}

static void hash_of(const char *p, char out[65]) {
    size_t n = 0;
    char *b = fs_read_all(p, &n);

    CHECK(b != NULL);
    if (!b) {
        out[0] = 0;
        return;
    }
    fs_sha256_hex(b, n, out);
    free(b);
}

static void fx_init(Fx *fx) {
    char tmpl[] = "/tmp/craft-stale-XXXXXX";

    CHECK(mkdtemp(tmpl) != NULL);
    snprintf(fx->dir, sizeof fx->dir, "%s", tmpl);
    fx->src = fs_join(fx->dir, "main.craft");
    fx->dep = fs_join(fx->dir, "dep.craft");
    fx->depsci = fs_join(fx->dir, "dep.crafti");
    fx->data = fs_join(fx->dir, "data.txt");
    fx->hdr = fs_join(fx->dir, "sys.h");
    fx->inc = fs_join(fx->dir, "inc");
    fx->incdep = fs_join(fx->inc, "dep.craft");
    CHECK(fs_mkdirs(fx->inc) == 0);
}

static void make_mod(Module *m, Fx *fx) {
    memset(m, 0, sizeof *m);
    m->path = fx->src;
    m->real = fx->src;
    m->rel = "main.craft";
    m->root = "file";
}

static void cfg_hash(Sema *s, char out[65]) {
    CfgKV kv[3];
    Sb cc, fp;
    uint32_t n = sci_config_extras(s, FPM_STRICT, kv, &cc, &fp);

    iface_config_hash(s->opts.tcfg, kv, n, out);
    sb_free(&cc);
    sb_free(&fp);
}

/* Reset the tree to the canonical contents a fresh interface describes. */
static void make_sci(Sema *s, Module *m, Sci *sc, Fx *fx) {
    SciImport *im;
    SciEmbed *e;
    CincRec *r;

    tcfg_host(s->opts.tcfg);
    putfile(fx->src, "const A: i32 = 1;\n");
    putfile(fx->dep, "const D: i32 = 2;\n");
    putfile(fx->depsci, "(sci 2)\n");
    putfile(fx->data, "embed-bytes\n");
    putfile(fx->hdr, "#define X 1\n");
    putfile(fx->incdep, "const D: i32 = 3;\n");

    memset(sc, 0, sizeof *sc);
    sc->version_known = true;
    sc->version = SC_SCI_VERSION;
    snprintf(sc->build_id, sizeof sc->build_id, "%s", sc_compiler_build_id);
    sc->unit_rel = m->rel;
    hash_of(fx->src, sc->source_hash);
    cfg_hash(s, sc->config_hash);

    sc->nimports = 1;
    sc->imports = arena_alloc(s->arena, sizeof *sc->imports);
    memset(sc->imports, 0, sizeof *sc->imports);
    im = &sc->imports[0];
    im->name = "dep.craft";
    im->rel = "dep.craft";
    im->root = "file";
    im->quoted = true;
    im->sci_path = fx->depsci;
    hash_of(fx->depsci, im->sci_hash);

    sc->nembeds = 1;
    sc->embeds = arena_alloc(s->arena, sizeof *sc->embeds);
    memset(sc->embeds, 0, sizeof *sc->embeds);
    e = &sc->embeds[0];
    e->rel = "data.txt";
    e->root_kind = 0;
    e->len = (uint64_t)fs_size(fx->data);
    hash_of(fx->data, e->sha);

    sc->ncincs = 1;
    sc->cincs = arena_alloc(s->arena, sizeof *sc->cincs);
    memset(sc->cincs, 0, sizeof *sc->cincs);
    r = &sc->cincs[0];
    r->name = "sys.h";
    r->quoted = true;
    r->root_kind = 0;
    r->rel = "sys.h";
    hash_of(fx->hdr, r->sha);
}

static void expect(Sema *s, Module *m, const Sci *sc, int reason, const char *what) {
    StaleWhy w;
    bool stale = sci_stale(s, m, sc, &w);

    CHECK(stale);
    CHECK_EQ_INT(w.reason, reason);
    if (what)
        CHECK_EQ_STR(w.what ? w.what : "", what);
}

int main(void) {
    Fx fx;
    SemaOpts o;
    TargetCfg t;
    Module m;
    Sci sc;
    const char *incdirs[1];
    Sema *s;
    StaleWhy w;

    fx_init(&fx);

    memset(&o, 0, sizeof o);
    memset(&t, 0, sizeof t);
    tcfg_host(&t);
    incdirs[0] = fx.inc;
    o.incdirs = incdirs;
    o.nincdirs = 1;
    o.tcfg = &t;
    s = sema_new(&o);
    make_mod(&m, &fx);

    /* a fresh interface agrees with source, imports, config, embeds, includes
       and C includes */
    make_sci(s, &m, &sc, &fx);
    CHECK(!sci_stale(s, &m, &sc, &w));
    CHECK_EQ_INT(w.reason, SW_NONE);

    /* SW_SRC: the unit's source bytes changed */
    make_sci(s, &m, &sc, &fx);
    putfile(fx.src, "const A: i32 = 9;\n");
    expect(s, &m, &sc, SW_SRC, fx.src);

    /* SW_IMPORT: the imported interface's recorded hash changed */
    make_sci(s, &m, &sc, &fx);
    putfile(fx.depsci, "(sci 2) changed\n");
    expect(s, &m, &sc, SW_IMPORT, "dep.craft");

    /* SW_CFG: the configuration hash changed */
    make_sci(s, &m, &sc, &fx);
    CHECK_EQ_INT(tcfg_set(&t, "debug", "true"), 0);
    expect(s, &m, &sc, SW_CFG, "config");

    /* SW_EMBED: an embedded file's content (and length) changed */
    make_sci(s, &m, &sc, &fx);
    putfile(fx.data, "other-bytes-longer\n");
    expect(s, &m, &sc, SW_EMBED, "data.txt");

    /* SW_INCLUDE: a quoted include now resolves through a different root */
    make_sci(s, &m, &sc, &fx);
    CHECK_EQ_INT(remove(fx.dep), 0);
    expect(s, &m, &sc, SW_INCLUDE, "dep.craft");

    /* SW_CINC: the C header's bytes changed */
    make_sci(s, &m, &sc, &fx);
    putfile(fx.hdr, "#define X 2\n");
    expect(s, &m, &sc, SW_CINC, "sys.h");

    /* SW_MISSING: there is no interface at all */
    CHECK(sci_stale(s, &m, NULL, &w));
    CHECK_EQ_INT(w.reason, SW_MISSING);
    CHECK_EQ_STR(w.what ? w.what : "", "main.craft");

    /* SW_VERSION: a newer version line is recorded, not trusted */
    {
        const char *txt = "(sci 999)\n";
        Sci *v = sci_read(s, "newer.crafti", txt, strlen(txt));

        CHECK(v != NULL);
        if (v)
            expect(s, &m, v, SW_VERSION, "999");
    }

    /* SW_VERSION: an unparsable version line leaves the version unknown */
    {
        const char *txt = "(sci xyz)\n";
        Sci *v = sci_read(s, "unknown.crafti", txt, strlen(txt));

        CHECK(v != NULL);
        if (v) {
            CHECK(!v->version_known);
            expect(s, &m, v, SW_VERSION, "0");
        }
    }

    free(fx.src);
    free(fx.dep);
    free(fx.depsci);
    free(fx.data);
    free(fx.hdr);
    free(fx.inc);
    free(fx.incdep);
    sema_free(s);
    TEST_MAIN_END()
}
