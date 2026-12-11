#define _POSIX_C_SOURCE 200809L

#include "harness.h"
#include "lower/cwriter.h"
#include "base/arena.h"
#include "base/srcmap.h"

#include <stdlib.h>

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static const char *after(const char *hay, const char *needle) {
    const char *p = strstr(hay, needle);

    return p ? p + strlen(needle) : NULL;
}

static void test_pragma_first(Arena *a) {
    Cw *w = cw_new(a, NULL, "x.sf", false);
    char *out = render(w);

    CHECK(strncmp(out, "#pragma STDC FP_CONTRACT OFF\n",
                  strlen("#pragma STDC FP_CONTRACT OFF\n")) == 0);
    free(out);
}

static void test_section_order(Arena *a) {
    Cw *w = cw_new(a, NULL, "x.sf", false);
    char *out, *p;
    const char *t;

    cw_include(w, "stdint.h", true);
    cw_layout_chk(w, LC_SIZE, "sizeof(int)", 4, "int");
    cw_printf(w, CW_TYPES_FWD, "TYPESFWD\n");
    cw_printf(w, CW_TYPES, "TYPES\n");
    cw_printf(w, CW_HELPERS, "HELPERS\n");
    cw_printf(w, CW_FOREIGN, "FOREIGN\n");
    cw_printf(w, CW_PROTOS, "PROTOS\n");
    cw_printf(w, CW_DATA, "DATA\n");
    cw_printf(w, CW_FUNCS, "FUNCS\n");
    out = render(w);

    t = after(out, "#pragma STDC FP_CONTRACT OFF\n");
    CHECK(t != NULL);
    p = (char *)t;
    CHECK(strstr(p, "#include <stdint.h>\n") == p);
    p = (char *)after(p, "#include <stdint.h>\n");
    CHECK(p != NULL && strstr(p, "TYPESFWD\n") == p);
    p = (char *)after(p, "TYPESFWD\n");
    CHECK(p != NULL && strstr(p, "TYPES\n") == p);
    /* A layout check names the tag and its fields, so it must follow the
       type definitions. */
    p = (char *)after(p, "TYPES\n");
    /* a layout assertion uses sizeof/_Alignof, so it follows the definitions */
    CHECK(p != NULL && strstr(p, "typedef char sc_layout_chk_0[") == p);
    p = (char *)after(p, "? 1 : -1];\n");
    CHECK(p != NULL && strstr(p, "HELPERS\n") == p);
    p = (char *)after(p, "HELPERS\n");
    CHECK(p != NULL && strstr(p, "FOREIGN\n") == p);
    p = (char *)after(p, "FOREIGN\n");
    CHECK(p != NULL && strstr(p, "PROTOS\n") == p);
    p = (char *)after(p, "PROTOS\n");
    CHECK(p != NULL && strstr(p, "DATA\n") == p);
    p = (char *)after(p, "DATA\n");
    CHECK(p != NULL && strstr(p, "FUNCS\n") == p);
    free(out);
}

static void test_include_dedupe(Arena *a) {
    Cw *w = cw_new(a, NULL, "x.sf", false);
    char *out;

    cw_include(w, "stdint.h", true);
    cw_include(w, "a.h", false);
    cw_include(w, "stdint.h", true);
    cw_include(w, "b.h", true);
    cw_include(w, "a.h", false);
    cw_include(w, "stdint.h", false);   /* quoting differs: kept */
    out = render(w);

    CHECK_EQ_STR(out,
        "#pragma STDC FP_CONTRACT OFF\n"
        "#include <stdint.h>\n"
        "#include \"a.h\"\n"
        "#include <b.h>\n"
        "#include \"stdint.h\"\n");
    free(out);
}

static void test_line_change_only(Arena *a) {
    SrcMap *sm = srcmap_new();
    FileId f = srcmap_add(sm, "src/foo.sf", "aaa\nbbb\nccc\n", 12);
    Cw *w = cw_new(a, sm, "unused", true);
    char *out;
    size_t n = 0;
    const char *p;

    cw_line(w, CW_DATA, (Pos){ f, 0 });    /* line 1 */
    cw_line(w, CW_DATA, (Pos){ f, 1 });    /* same line: no emit */
    cw_line(w, CW_DATA, (Pos){ f, 4 });    /* line 2 */
    cw_line(w, CW_DATA, (Pos){ f, 5 });    /* same line: no emit */
    cw_line(w, CW_DATA, (Pos){ f, 8 });    /* line 3 */
    out = render(w);

    for (p = out; (p = strstr(p, "#line ")) != NULL; p += 6)
        n++;
    CHECK_EQ_INT(n, 3);
    CHECK(strstr(out, "#line 1 \"src/foo.sf\"\n") != NULL);
    CHECK(strstr(out, "#line 2 \"src/foo.sf\"\n") != NULL);
    CHECK(strstr(out, "#line 3 \"src/foo.sf\"\n") != NULL);
    free(out);
    srcmap_free(sm);
}

static void test_line_disabled(Arena *a) {
    SrcMap *sm = srcmap_new();
    FileId f = srcmap_add(sm, "src/foo.sf", "aaa\nbbb\n", 8);
    Cw *w = cw_new(a, sm, "unused", false);
    char *out;

    cw_line(w, CW_DATA, (Pos){ f, 0 });
    cw_line(w, CW_DATA, (Pos){ f, 4 });
    out = render(w);

    CHECK(strstr(out, "#line") == NULL);
    free(out);
    srcmap_free(sm);
}

static void test_line_escape(Arena *a) {
    SrcMap *sm = srcmap_new();
    FileId f = srcmap_add(sm, "a\"b\\c.sf", "x\ny\n", 4);
    Cw *w = cw_new(a, sm, "unused", true);
    char *out;

    cw_line(w, CW_DATA, (Pos){ f, 0 });
    out = render(w);

    CHECK(strstr(out, "#line 1 \"a\\\"b\\\\c.sf\"\n") != NULL);
    free(out);
    srcmap_free(sm);
}

static void test_once_rehash(Arena *a) {
    Cw *w = cw_new(a, NULL, "x.sf", false);
    char key[32];
    int first = 0, repeat = 0;
    int i;

    /* More than the initial capacity, so the table rehashes while filling;
       every key must still be reported exactly once. */
    for (i = 0; i < 100; i++) {
        snprintf(key, sizeof key, "key_%d", i);
        if (cw_once(w, key))
            first++;
    }
    for (i = 0; i < 100; i++) {
        snprintf(key, sizeof key, "key_%d", i);
        if (cw_once(w, key))
            repeat++;
    }
    CHECK_EQ_INT(first, 100);
    CHECK_EQ_INT(repeat, 0);
}

static void test_layout_checks(Arena *a) {
    Cw *w = cw_new(a, NULL, "x.sf", false);
    unsigned id0, id1, id2, id3;
    const LayoutChk *chks;
    size_t n = 0;
    char want[128];
    char *out;

    id0 = cw_layout_chk(w, LC_WIDTH, "sizeof(struct A) * 8", 64, "A width");
    id1 = cw_layout_chk(w, LC_SIZE, "sizeof(struct A)", 8, "A size");
    id2 = cw_layout_chk(w, LC_ALIGN, "_Alignof(struct A)", 8, "A align");
    id3 = cw_layout_chk(w, LC_OFFSET, "offsetof(struct A, b)", 4, "A.b offset");
    CHECK_EQ_INT(id0, 0);
    CHECK_EQ_INT(id1, 1);
    CHECK_EQ_INT(id2, 2);
    CHECK_EQ_INT(id3, 3);

    chks = cw_checks(w, &n);
    CHECK_EQ_INT(n, 4);
    CHECK_EQ_INT(chks[0].kind, LC_WIDTH);
    CHECK_EQ_INT(chks[1].kind, LC_SIZE);
    CHECK_EQ_INT(chks[2].kind, LC_ALIGN);
    CHECK_EQ_INT(chks[3].kind, LC_OFFSET);
    CHECK_EQ_U64(chks[3].expect, 4);
    CHECK_EQ_STR(chks[3].c_expr, "offsetof(struct A, b)");

    out = render(w);
    snprintf(want, sizeof want,
             "typedef char sc_layout_chk_0[(sizeof(struct A) * 8 == 64) ? 1 : -1];\n");
    CHECK(strstr(out, want) != NULL);
    snprintf(want, sizeof want,
             "typedef char sc_layout_chk_1[(sizeof(struct A) == 8) ? 1 : -1];\n");
    CHECK(strstr(out, want) != NULL);
    snprintf(want, sizeof want,
             "typedef char sc_layout_chk_2[(_Alignof(struct A) == 8) ? 1 : -1];\n");
    CHECK(strstr(out, want) != NULL);
    snprintf(want, sizeof want,
             "typedef char sc_layout_chk_3[(offsetof(struct A, b) == 4) ? 1 : -1];\n");
    CHECK(strstr(out, want) != NULL);
    free(out);
}

int main(void) {
    Arena *a = arena_new();

    test_pragma_first(a);
    test_section_order(a);
    test_include_dedupe(a);
    test_line_change_only(a);
    test_line_disabled(a);
    test_line_escape(a);
    test_once_rehash(a);
    test_layout_checks(a);

    arena_free(a);
    TEST_MAIN_END()
}
