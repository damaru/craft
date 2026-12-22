#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include "base/arena.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "driver/sci_fnsum.h"
#include "driver/sci_m6.h"
#include "driver/sumry.h"
#include "sema/hir.h"
#include "sema/interface.h"
#include "sema/sci_doc.h"
#include "sema/sci_sections.h"
#include "sema/sema.h"
#include "sema/sexp.h"
#include "lower/cwriter.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HirDef *add_item(Sema *s, HirUnit *u, DefKind kind, const char *name,
                        uint32_t flags) {
    HirDef *d = hdef_new(s, kind, intern(s->in, name, strlen(name)),
                         (Pos){ 0, 0 }, u);
    HirDef **v;

    d->flags |= flags;
    v = arena_alloc(s->arena, (u->items.n + 1) * sizeof *v);
    if (u->items.n)
        memcpy(v, u->items.v, u->items.n * sizeof *v);
    v[u->items.n++] = d;
    u->items.v = v;
    return d;
}

static void reg_kinds(void) {
    const IfaceKind *k;

    sci_m6_register();
    sci_m6_register();   /* idempotent */
    k = iface_kind_find("layout");
    CHECK(k != NULL && k->write != NULL && k->read != NULL);
    k = iface_kind_find("cexports");
    CHECK(k != NULL && k->write != NULL && k->read != NULL);
    k = iface_kind_find("fnsum");
    CHECK(k != NULL && k->write != NULL && k->read != NULL);
    CHECK(iface_kind_find("@layout") == iface_kind_find("layout"));
    CHECK(iface_kind_find("@cexports") == iface_kind_find("cexports"));
    CHECK(iface_kind_find("@fnsum") == iface_kind_find("fnsum"));
}

static void roundtrip_all_sections(void) {
    Sema *s, *s2;
    HirUnit u;
    Module mod;
    LayoutChk lc[4];
    HirDef *d;
    SciFnsumRec r;
    const char *cal1[] = { "sc_foo", "sc_bar" };
    const char *cal2[] = { "sc_bar", "sc_baz" };
    char *text;
    size_t n = 0;
    FILE *f;
    char *buf = NULL;
    size_t blen = 0;
    Sci *sc;
    const SexpSection *sec;
    Arena *a;
    SciLayoutRec *lr = NULL;
    size_t nlr = 0;
    SciCExportRec *er = NULL;
    size_t ner = 0;
    SciFnsumRec *fr = NULL;
    size_t nfr = 0;
    const char *src = "pub fn alpha() { }\n";

    memset(&u, 0, sizeof u);
    memset(&mod, 0, sizeof mod);
    memset(lc, 0, sizeof lc);
    s = sema_new(NULL);
    mod.rel = "pkg/unit.craft";
    mod.path = "/tmp/pkg/unit.craft";
    mod.unit = &u;
    u.mod = &mod;
    u.file = srcmap_add(s->map, "pkg/unit.craft", src, strlen(src));

    lc[0].id = 0; lc[0].kind = LC_WIDTH; lc[0].expect = 4;
    lc[0].what = "i32 width"; lc[0].c_expr = "sizeof(i32)";
    lc[1].id = 1; lc[1].kind = LC_SIZE; lc[1].expect = 16;
    lc[1].what = "struct S size"; lc[1].c_expr = "sizeof(struct S)";
    lc[2].id = 2; lc[2].kind = LC_ALIGN; lc[2].expect = 8;
    lc[2].what = "struct S align"; lc[2].c_expr = "_Alignof(struct S)";
    lc[3].id = 3; lc[3].kind = LC_OFFSET; lc[3].expect = 24;
    lc[3].what = "S.field offset"; lc[3].c_expr = "offsetof(struct S, field)";
    u.layouts = lc;
    u.nlayouts = 4;

    d = add_item(s, &u, DK_FN, "alpha", DF_PUB);
    d->as.fn.cname = "alpha_c";
    add_item(s, &u, DK_FN, "beta", DF_PUB);
    add_item(s, &u, DK_FN, "cfunc", DF_PUB | DF_EXPORT_C);
    add_item(s, &u, DK_FN, "main", 0);
    add_item(s, &u, DK_FN, "hidden_fn", 0);

    memset(&r, 0, sizeof r);
    r.cname = "main";
    r.bits = (1u << CAP_THREAD) | (1u << CAP_OS);
    r.callees = cal1;
    r.ncallees = 2;
    CHECK(sci_fnsum_add(s, &u, &r));
    r.bits = (1u << CAP_FS);
    r.callees = cal2;
    r.ncallees = 2;
    CHECK(sci_fnsum_add(s, &u, &r));
    memset(&r, 0, sizeof r);
    r.cname = "helper";
    r.bits = (1u << CAP_NET);
    CHECK(sci_fnsum_add(s, &u, &r));

    f = open_memstream(&buf, &blen);
    CHECK(f != NULL);
    CHECK_EQ_INT(sci_write(s, &u, f), 0);
    fclose(f);
    text = buf;
    n = blen;
    CHECK(text != NULL);
    if (!text) {
        sci_fnsum_reset(s, &u);
        sema_free(s);
        return;
    }

    CHECK(strstr(text, "(@layout\n") != NULL);
    CHECK(strstr(text, "(layout 0 width 4 \"i32 width\" \"sizeof(i32)\")") != NULL);
    CHECK(strstr(text, "(layout 1 size 16 \"struct S size\" \"sizeof(struct S)\")") != NULL);
    CHECK(strstr(text, "(layout 2 align 8 \"struct S align\" \"_Alignof(struct S)\")") != NULL);
    CHECK(strstr(text, "(layout 3 offset 24 \"S.field offset\" \"offsetof(struct S, field)\")") != NULL);
    CHECK(strstr(text, "(@cexports\n") != NULL);
    CHECK(strstr(text, "(cexport alpha fn \"alpha_c\" pub)") != NULL);
    CHECK(strstr(text, "(cexport beta fn \"sc_U3pkgU4unitU5craftF4beta\" pub)") != NULL);
    CHECK(strstr(text, "(cexport cfunc fn \"cfunc\" pub)") != NULL);
    CHECK(strstr(text, "(cexport main fn \"main\")") != NULL);
    CHECK(strstr(text, "hidden_fn") == NULL);
    CHECK(strstr(text, "(@fnsum\n") != NULL);
    CHECK(strstr(text, "(fn \"main\" (caps 7) (calls \"sc_foo\" \"sc_bar\" \"sc_baz\"))") != NULL);
    CHECK(strstr(text, "(fn \"helper\" (caps 16) (calls))") != NULL);

    /* M2's reader dispatches the three registered sections. */
    s2 = sema_new(NULL);
    sc = sci_read(s2, "unit.crafti", text, n);
    CHECK(sc != NULL);
    CHECK_EQ_INT(diags_count(s2->diags, SEV_ERROR), 0);
    if (sc) {
        a = arena_new();
        sec = sexp_section_find(sc->doc, "layout");
        CHECK(sec != NULL);
        if (sec) {
            CHECK(sci_layout_parse(sec->form, a, &lr, &nlr));
            CHECK_EQ_INT(nlr, 4);
            if (nlr == 4) {
                CHECK_EQ_INT(lr[0].kind, LC_WIDTH);
                CHECK_EQ_U64(lr[0].expect, 4);
                CHECK_EQ_STR(lr[0].what, "i32 width");
                CHECK_EQ_STR(lr[0].c_expr, "sizeof(i32)");
                CHECK_EQ_INT(lr[2].kind, LC_ALIGN);
                CHECK_EQ_U64(lr[2].expect, 8);
                CHECK_EQ_INT(lr[3].kind, LC_OFFSET);
                CHECK_EQ_U64(lr[3].expect, 24);
                CHECK_EQ_STR(lr[3].what, "S.field offset");
            }
        }
        sec = sexp_section_find(sc->doc, "cexports");
        CHECK(sec != NULL);
        if (sec) {
            CHECK(sci_cexports_parse(sec->form, a, &er, &ner));
            CHECK_EQ_INT(ner, 4);
            if (ner == 4) {
                CHECK_EQ_STR(er[0].name, "alpha");
                CHECK_EQ_STR(er[0].kind, "fn");
                CHECK_EQ_STR(er[0].cname, "alpha_c");
                CHECK(er[0].pub && !er[0].hidden);
                CHECK_EQ_STR(er[1].name, "beta");
                CHECK_EQ_STR(er[1].cname, "sc_U3pkgU4unitU5craftF4beta");
                CHECK(er[1].pub && !er[1].hidden);
                CHECK_EQ_STR(er[2].cname, "cfunc");
                CHECK_EQ_STR(er[3].name, "main");
                CHECK_EQ_STR(er[3].cname, "main");
                CHECK(!er[3].pub && !er[3].hidden);
            }
        }
        sec = sexp_section_find(sc->doc, "fnsum");
        CHECK(sec != NULL);
        if (sec) {
            CHECK(sci_fnsum_parse(sec->form, a, &fr, &nfr));
            CHECK_EQ_INT(nfr, 2);
            if (nfr == 2) {
                CHECK_EQ_STR(fr[0].cname, "main");
                CHECK_EQ_U64(fr[0].bits, 7);
                CHECK_EQ_INT(fr[0].ncallees, 3);
                if (fr[0].ncallees == 3) {
                    CHECK_EQ_STR(fr[0].callees[0], "sc_foo");
                    CHECK_EQ_STR(fr[0].callees[1], "sc_bar");
                    CHECK_EQ_STR(fr[0].callees[2], "sc_baz");
                }
                CHECK_EQ_STR(fr[1].cname, "helper");
                CHECK_EQ_U64(fr[1].bits, 16);
                CHECK_EQ_INT(fr[1].ncallees, 0);
            }
        }
        arena_free(a);
    }

    sci_fnsum_reset(s, &u);
    sema_free(s2);
    free(text);
    sema_free(s);
}

static void hidden_export_parse(void) {
    const char *src =
        "(sci 3)\n"
        "(@cexports\n"
        "  (cexport secret fn \"__craft_ct_0123456789abcdef_secret\" hidden)\n"
        "  (cexport shown fn \"shown_c\" pub)\n"
        ")\n";
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    SexpDoc *doc = sexp_doc_new();
    SexpNode *root;
    const SexpSection *sx;
    Arena *a = arena_new();
    SciCExportRec *er = NULL;
    size_t ner = 0;

    root = sexp_read(doc, d, (FileId)0, src, strlen(src));
    CHECK(root != NULL);
    CHECK_EQ_INT(diags_count(d, SEV_ERROR), 0);
    sx = sexp_section_find(doc, "cexports");
    CHECK(sx != NULL);
    if (sx) {
        CHECK(sci_cexports_parse(sx->form, a, &er, &ner));
        CHECK_EQ_INT(ner, 2);
        if (ner == 2) {
            CHECK_EQ_STR(er[0].name, "secret");
            CHECK_EQ_STR(er[0].kind, "fn");
            CHECK_EQ_STR(er[0].cname, "__craft_ct_0123456789abcdef_secret");
            CHECK(!er[0].pub);
            CHECK(er[0].hidden);
            CHECK_EQ_STR(er[1].name, "shown");
            CHECK(er[1].pub);
            CHECK(!er[1].hidden);
        }
    }

    /* Malformed records are rejected. */
    {
        const char *bad_src =
            "(@cexports (cexport only_name fn))\n";
        SexpDoc *bdoc = sexp_doc_new();
        Diags *bd = diags_new(m);
        SexpNode *br = sexp_read(bdoc, bd, (FileId)0, bad_src, strlen(bad_src));
        Arena *ba = arena_new();
        SciCExportRec *brv = NULL;
        size_t bn = 7;
        const SexpSection *bs = sexp_section_find(bdoc, "cexports");

        CHECK(br != NULL && bs != NULL);
        if (bs)
            CHECK(!sci_cexports_parse(bs->form, ba, &brv, &bn));
        CHECK_EQ_INT(bn, 0);
        arena_free(ba);
        sexp_doc_free(bdoc);
        diags_free(bd);
    }
    arena_free(a);
    sexp_doc_free(doc);
    diags_free(d);
    srcmap_free(m);
}

static void unknown_foreign_section_rewrite(void) {
    const char *foreign =
        "(@x-future\n"
        "  (keep   \"verbatim\"  spacing)\n"
        ")";
    char prev_text[1024];
    Sema *s;
    HirUnit u;
    Module mod;
    Sci *prev;
    LayoutChk lc;
    char *buf = NULL;
    size_t blen = 0;
    FILE *f;
    const char *src = "fn main() { }\n";

    snprintf(prev_text, sizeof prev_text,
             "(sci 3)\n"
             "(@unit)\n"
             "(@decls)\n"
             "(@layout\n"
             "  (layout 0 width 8 \"old width\" \"sizeof(old)\")\n"
             ")\n"
             "%s\n", foreign);
    s = sema_new(NULL);
    prev = sci_read(s, "prev.crafti", prev_text, strlen(prev_text));
    CHECK(prev != NULL);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    if (prev) {
        memset(&u, 0, sizeof u);
        memset(&mod, 0, sizeof mod);
        memset(&lc, 0, sizeof lc);
        mod.rel = "main.craft";
        mod.unit = &u;
        u.mod = &mod;
        u.file = srcmap_add(s->map, "main.craft", src, strlen(src));
        lc.id = 1;
        lc.kind = LC_SIZE;
        lc.expect = 16;
        lc.what = "current size";
        lc.c_expr = "sizeof(S)";
        u.layouts = &lc;
        u.nlayouts = 1;

        f = open_memstream(&buf, &blen);
        CHECK(f != NULL);
        CHECK_EQ_INT(sci_write_doc(s, &u, prev, f), 0);
        fclose(f);
        CHECK(buf != NULL);
        if (buf) {
            CHECK(strstr(buf, "(sci 3)") != NULL);
            /* The registered section is regenerated from the unit. */
            CHECK(strstr(buf, "(layout 1 size 16 \"current size\" \"sizeof(S)\")") != NULL);
            CHECK(strstr(buf, "old width") == NULL);
            CHECK(strstr(buf, "sizeof(old)") == NULL);
            /* The unknown foreign section survives byte for byte. */
            CHECK(strstr(buf, foreign) != NULL);
            free(buf);
        }
    }
    sema_free(s);
}

int main(void) {
    reg_kinds();
    roundtrip_all_sections();
    hidden_export_parse();
    unknown_foreign_section_rewrite();
    TEST_MAIN_END()
}
