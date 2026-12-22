/* M4b B33: the `@inline` section round-trips an exported generic body
   (B32, iface_inline.c).

   The writer is driven from a real checked unit (a `pub` generic `gen`) so the
   record carries a real HIR body; the reader is a fresh Sema that loads the
   same source, drops the body of the exported stub (`as.fn.body = NULL`) and
   reads the section text back into a queued record.  `iface_inline_attach`
   then links the body onto the stub, which is what an importer sees.

   Unknown records: `iface_inline_read` validates strictly (iface_inline.c: a
   record kind other than `fn`/`method`, or a malformed record, makes the
   callback return non-zero and `sci_read` rejects the section).  So an
   unrecognised entry is NOT preserved here: the test asserts that documented
   behaviour.  Preserving an unknown *section* is M2's `sci_read` job and is
   covered by test_sci_roundtrip.c. */

#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include "arena.h"
#include "base/strbuf.h"
#include "ct/ct.h"
#include "diag.h"
#include "intern.h"
#include "sema/gen_hir.h"
#include "sema/hir.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/iface_inline.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/sci_doc.h"
#include "sema/sema.h"
#include "sema/sexp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static SemaPlugin gen_plugins[1];

static Sema *mk_sema(void) {
    SemaOpts o;
    Sema *s;

    memset(&o, 0, sizeof o);
    gen_plugins[0] = generics_plugin;
    o.plugins = gen_plugins;
    o.nplugins = 1;
    s = sema_new(&o);
    if (s) {
        (void)prelude_load(s);
        ct_install(s);
    }
    return s;
}

static int spit(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    int rc;

    if (!f)
        return -1;
    rc = fputs(text, f) >= 0 ? 0 : -1;
    return fclose(f) == 0 ? rc : -1;
}

static HirDef *find_fn(Sema *s, HirUnit *u, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));
    uint32_t i;

    for (i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];

        if (d && d->kind == DK_FN && d->name == sym)
            return d;
    }
    return NULL;
}

int main(void) {
    static const char *const src =
        "pub fn gen(T: type, x: T) -> T {\n"
        "    return x;\n"
        "}\n";
    char dir[] = "/tmp/craft-inl-XXXXXX";
    char path[512];
    Sema *s1, *s2;
    HirUnit *u1, *u2;
    HirDef *d1, *d2;
    Module *m2;
    const IfaceKind *k;
    Sb out;
    const char *text;
    SexpDoc *doc;
    Diags *dg;
    SrcMap *map;
    SexpNode *root, *section;
    HirBlock *b;
    Sym gen;

    CHECK(mkdtemp(dir) != NULL);
    snprintf(path, sizeof path, "%s/unit.craft", dir);
    CHECK(spit(path, src) == 0);

    /* ---- write side: a checked unit with a pub generic body ---- */
    s1 = mk_sema();
    CHECK(s1 != NULL);
    if (!s1)
        TEST_MAIN_END();
    u1 = sema_load_main(s1, path);
    CHECK(u1 != NULL);
    if (!u1) {
        sema_free(s1);
        TEST_MAIN_END();
    }
    CHECK_EQ_INT(unit_process(s1, u1), 0);
    CHECK_EQ_INT((int)diags_count(s1->diags, SEV_ERROR), 0);
    d1 = find_fn(s1, u1, "gen");
    CHECK(d1 != NULL);
    CHECK(d1 && d1->as.fn.body != NULL);
    CHECK_EQ_INT(iface_inline_register(), 0);

    k = iface_kind_find("@inline");
    CHECK(k != NULL && k->write && k->read);
    if (!k || !k->write || !k->read) {
        sema_free(s1);
        TEST_MAIN_END();
    }
    sb_init(&out);
    CHECK_EQ_INT(k->write(s1, u1, &out), 0);
    text = sb_str(&out);
    fprintf(stderr, "TEXT=[%s]\n", text ? text : "(null)");
    CHECK(text != NULL);
    if (!text) {
        sb_free(&out);
        sema_free(s1);
        TEST_MAIN_END();
    }
    CHECK(strstr(text, "(@inline") != NULL);
    CHECK(strstr(text, "(fn \"") != NULL);
    CHECK(strstr(text, " gen ") != NULL);
    CHECK(strstr(text, "(body (block") != NULL);
    CHECK(strstr(text, "(return") != NULL);

    /* ---- read side: fresh Sema, exported stub without a body ---- */
    s2 = mk_sema();
    CHECK(s2 != NULL);
    if (s2) {
        u2 = sema_load_main(s2, path);
        CHECK(u2 != NULL);
        if (u2) {
            CHECK_EQ_INT(unit_process(s2, u2), 0);
            CHECK_EQ_INT((int)diags_count(s2->diags, SEV_ERROR), 0);
            d2 = find_fn(s2, u2, "gen");
            CHECK(d2 != NULL);
            m2 = d2 ? d2->unit->mod : NULL;
            CHECK(m2 != NULL && m2->exp != NULL);
            gen = intern(s2->in, "gen", 3);
            if (d2 && m2 && m2->exp) {
                HirDef *stub = scope_member(m2->exp->pub, gen);

                CHECK(stub != NULL);
                if (stub) {
                    stub->as.fn.body = NULL;
                    CHECK(iface_inline_body(s2, m2, gen) == NULL);
                }
            }

            map = srcmap_new();
            dg = diags_new(map);
            doc = sexp_doc_new();
            root = sexp_read(doc, dg, (FileId)0, text, sb_len(&out));
            CHECK(root != NULL && root->kids != NULL);
            section = root && root->kids ? root->kids : NULL;
            if (section) {
                CHECK_EQ_INT(k->read(s2, NULL, section), 0);
                CHECK_EQ_INT(iface_inline_attach(s2, m2), 1);
                b = iface_inline_body(s2, m2, gen);
                CHECK(b != NULL);
                if (b) {
                    CHECK_EQ_INT(b->stmts.n, 1);
                    if (b->stmts.n == 1) {
                        CHECK_EQ_INT(b->stmts.v[0]->kind, HS_RETURN);
                        CHECK(b->stmts.v[0]->e != NULL);
                        CHECK_EQ_INT(b->stmts.v[0]->e->kind, HX_LOCAL);
                    }
                }
                /* Idempotent: a stub that already has a body is left alone. */
                CHECK_EQ_INT(iface_inline_attach(s2, m2), 0);
            }
            sexp_doc_free(doc);
            diags_free(dg);
            srcmap_free(map);

            /* An unrecognised record: iface_inline_read validates strictly and
               rejects the whole section (returns non-zero); it does not drop
               the record silently and it does not preserve it. */
            {
                static const char *const bad =
                    "(@inline (bogus \"x.craft\" gen) (fn \"x.craft\" gen (body (block (stmts) _))))";
                SexpDoc *bd = sexp_doc_new();
                Diags *bdg;
                SrcMap *bmap = srcmap_new();
                SexpNode *br;

                bdg = diags_new(bmap);
                br = sexp_read(bd, bdg, (FileId)0, bad, strlen(bad));
                CHECK(br != NULL && br->kids != NULL);
                if (br && br->kids)
                    CHECK(k->read(s2, NULL, br->kids) != 0);
                sexp_doc_free(bd);
                diags_free(bdg);
                srcmap_free(bmap);
            }
        }
        sema_free(s2);
    }
    sb_free(&out);
    sema_free(s1);
    TEST_MAIN_END()
}
