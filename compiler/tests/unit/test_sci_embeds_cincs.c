#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include "base/strbuf.h"
#include "ct/embed.h"
#include "sema/fsutil.h"
#include "sema/sci_doc.h"
#include "sema/sci_int.h"
#include "sema/sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* M2c item 3b: @embeds and @cincs are written, read back, and a whole-document
   rewrite keeps a section this compiler does not own. */

static char *write_unit(Sema *s, HirUnit *u, const Sci *prev) {
    char path[] = "/tmp/craft-sci-write-XXXXXX";
    int fd = mkstemp(path);
    FILE *f;
    char *text;
    size_t n = 0;

    CHECK(fd >= 0);
    if (fd < 0)
        return NULL;
    f = fdopen(fd, "wb");
    CHECK(f != NULL);
    if (!f)
        return NULL;
    if (prev)
        CHECK(sci_write_doc(s, u, prev, f) == 0);
    else
        CHECK(sci_write(s, u, f) == 0);
    fclose(f);
    text = fs_read_all(path, &n);
    remove(path);
    CHECK(text != NULL);
    return text;
}

static void test_embeds_and_cincs_are_written(void) {
    SemaOpts o;
    Sema *s;

    memset(&o, 0, sizeof o);
    s = sema_new(&o);
    HirUnit u;
    char *text;

    memset(&u, 0, sizeof u);
    {
        const char *src = "const A: i32 = 1;\n";

        u.file = srcmap_add(s->map, "main.craft", src, strlen(src));
    }
    u.embeds = arena_alloc(s->arena, 2 * sizeof *u.embeds);
    memset(u.embeds, 0, 2 * sizeof *u.embeds);
    u.nembeds = 2;
    u.embeds[0].root_kind = 0;
    u.embeds[0].rel = "data/a.txt";
    u.embeds[0].len = 12;
    snprintf(u.embeds[0].sha, sizeof u.embeds[0].sha, "%064d", 0);
    u.embeds[1].root_kind = 2;
    u.embeds[1].rel = "b.bin";
    u.embeds[1].len = 4096;
    snprintf(u.embeds[1].sha, sizeof u.embeds[1].sha, "%064d", 1);

    u.cincs = arena_alloc(s->arena, sizeof *u.cincs);
    memset(u.cincs, 0, sizeof *u.cincs);
    u.ncincs = 1;
    u.cincs[0].name = "stdio.h";
    u.cincs[0].quoted = false;
    u.cincs[0].root_kind = -1;
    u.cincs[0].rel = "stdio.h";
    snprintf(u.cincs[0].sha, sizeof u.cincs[0].sha, "%064d", 2);
    snprintf(u.cincs[0].macros, sizeof u.cincs[0].macros, "%064d", 3);
    u.cincs[0].cc = "family=gcc\nmacro=x\nversion=1\n";

    text = write_unit(s, &u, NULL);
    CHECK(text != NULL);
    if (text) {
        CHECK(strstr(text, "(@embeds") != NULL);
        CHECK(strstr(text, "(embed \"data/a.txt\" (root file) (len 12)") != NULL);
        /* the include root is an index, not the word `include`: the second
           -I directory must not read back as the first one */
        CHECK(strstr(text, "(embed \"b.bin\" (root 2) (len 4096)") != NULL);
        CHECK(strstr(text, "(@cincs") != NULL);
        CHECK(strstr(text, "(cinclude \"stdio.h\" bare (found (root cc) (rel \"stdio.h\"))") != NULL);
        /* the cinclude is not an import: it must not appear under @imports */
        CHECK(strstr(text, "(@imports)") != NULL);
        CHECK(strstr(text, "(macros \"") != NULL);
        CHECK(strstr(text, "(cc \"family=gcc\\nmacro=x\\nversion=1\\n\")") != NULL);
        {
            /* the reader round-trips what the writer produced: the embed
               roots/rels/hashes and the cinclude's root, rel, sha, macro
               hash and compiler identity */
            Sci *sc = sci_read(s, "<test>", text, strlen(text));

            CHECK(sc != NULL);
            if (sc) {
                CHECK_EQ_INT(sc->nembeds, 2);
                CHECK_EQ_INT(sc->ncincs, 1);
                if (sc->nembeds == 2) {
                    CHECK_EQ_INT(sc->embeds[0].root_kind, 0);
                    CHECK_EQ_STR(sc->embeds[0].rel, "data/a.txt");
                    CHECK_EQ_INT(sc->embeds[0].len, 12);
                    CHECK_EQ_INT(sc->embeds[1].root_kind, 2);
                    CHECK_EQ_STR(sc->embeds[1].rel, "b.bin");
                    CHECK_EQ_INT(sc->embeds[1].len, 4096);
                }
                if (sc->ncincs == 1) {
                    const CincRec *cr = &sc->cincs[0];

                    CHECK_EQ_STR(cr->name, "stdio.h");
                    CHECK_EQ_INT(cr->quoted, 0);
                    CHECK_EQ_INT(cr->root_kind, -1);
                    CHECK_EQ_STR(cr->rel, "stdio.h");
                    CHECK_EQ_STR(cr->sha, u.cincs[0].sha);
                    CHECK_EQ_STR(cr->macros, u.cincs[0].macros);
                    CHECK_EQ_STR(cr->cc, "family=gcc\nmacro=x\nversion=1\n");
                }
            }
        }
        free(text);
    }
    sema_free(s);
}

static void test_rewrite_keeps_foreign_sections(void) {
    SemaOpts o;
    Sema *s;

    memset(&o, 0, sizeof o);
    s = sema_new(&o);
    HirUnit u;
    SexpDoc *doc;
    Sci prev;
    char *text;
    SrcMap *map = srcmap_new();
    Diags *d = diags_new(map);
    const char *iface =
        "(sci 3)\n"
        "(@unit)\n"
        "(@decls)\n"
        "(@sats\n"
        "  (sat Copy (prim i32))\n"
        ")\n"
        "(@x-future\n"
        "  (whatever \"kept verbatim\")\n"
        ")\n";

    memset(&u, 0, sizeof u);
    {
        const char *src = "const A: i32 = 1;\n";

        u.file = srcmap_add(s->map, "main.craft", src, strlen(src));
    }
    doc = sexp_doc_new();
    CHECK(sexp_read(doc, d, srcmap_add(map, "<test>", iface, strlen(iface)), iface, strlen(iface)) != NULL);
    memset(&prev, 0, sizeof prev);
    prev.doc = doc;

    text = write_unit(s, &u, &prev);
    CHECK(text != NULL);
    if (text) {
        /* owned sections are regenerated */
        CHECK(strstr(text, "(sci 3)") != NULL);
        /* foreign sections survive byte for byte */
        CHECK(strstr(text, "(@sats\n  (sat Copy (prim i32))\n)") != NULL);
        CHECK(strstr(text, "(@x-future\n  (whatever \"kept verbatim\")\n)") != NULL);
        free(text);
    }
    sexp_doc_free(doc);
    diags_free(d);
    srcmap_free(map);
    sema_free(s);
}

int main(void) {
    test_embeds_and_cincs_are_written();
    test_rewrite_keeps_foreign_sections();
    TEST_MAIN_END()
}
