#include "srcmap.h"
#include "harness.h"
#include <string.h>

static LineCol lc(const SrcMap *m, FileId f, uint32_t off) {
    Pos p = { f, off };
    return srcmap_linecol(m, p);
}

static void t_empty(void) {
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "e.craft", "", 0);
    LineCol c = lc(m, f, 0);
    CHECK(c.line == 1 && c.col == 1);
    srcmap_free(m);
}

static void t_nonl(void) {
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "a.craft", "abc", 3);
    for (uint32_t i = 0; i <= 3; i++) {
        LineCol c = lc(m, f, i);
        CHECK(c.line == 1);
        CHECK(c.col == i + 1);
    }
    srcmap_free(m);
}

static void t_lines(void) {
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "l.craft", "ab\ncd\n", 6);
    LineCol c = lc(m, f, 3);
    CHECK(c.line == 2 && c.col == 1);
    c = lc(m, f, 6);
    CHECK(c.line == 3 && c.col == 1);
    c = lc(m, f, 2);
    CHECK(c.line == 1 && c.col == 3);
    c = lc(m, f, 5);
    CHECK(c.line == 2 && c.col == 3);
    srcmap_free(m);
}

static void t_crlf(void) {
    const char *l = "one\ntwo\n\nthree";
    const char *c = "one\r\ntwo\r\n\r\nthree";
    size_t ln = strlen(l), cn = strlen(c);
    SrcMap *m = srcmap_new();
    FileId fl = srcmap_add(m, "l.craft", l, ln);
    FileId fc = srcmap_add(m, "c.craft", c, cn);
    size_t j = 0;
    for (size_t i = 0; i < cn; i++) {
        if (c[i] == '\r')
            continue;
        if (c[i] != '\n') {
            LineCol a = lc(m, fl, (uint32_t)j);
            LineCol b = lc(m, fc, (uint32_t)i);
            CHECK(l[j] == c[i]);
            CHECK(a.line == b.line);
            CHECK(a.col == b.col);
        }
        j++;
    }
    CHECK(j == ln);
    LineCol a = lc(m, fl, (uint32_t)ln);
    LineCol b = lc(m, fc, (uint32_t)cn);
    CHECK(a.line == b.line && a.col == b.col);
    CHECK(a.line == 4 && a.col == 6);
    srcmap_free(m);
}

static void t_cr_edges(void) {
    SrcMap *m = srcmap_new();
    FileId a = srcmap_add(m, "a.craft", "a\rb", 3);
    FileId b = srcmap_add(m, "b.craft", "ab\r\ncd", 6);
    FileId c = srcmap_add(m, "c.craft", "ab\ncd", 5);
    FileId n = srcmap_add(m, "n.craft", "\n", 1);
    LineCol x = lc(m, a, 2);
    CHECK(x.line == 1 && x.col == 3);
    x = lc(m, b, 2);
    CHECK(x.line == 1 && x.col == 3);
    x = lc(m, c, 2);
    CHECK(x.line == 1 && x.col == 3);
    x = lc(m, n, 0);
    CHECK(x.line == 1 && x.col == 1);
    x = lc(m, n, 1);
    CHECK(x.line == 2 && x.col == 1);
    srcmap_free(m);
}

static void t_tab_utf8(void) {
    SrcMap *m = srcmap_new();
    FileId t = srcmap_add(m, "t.craft", "\tx", 2);
    FileId u = srcmap_add(m, "u.craft", "\xc3\xa9=1", 4);
    LineCol c = lc(m, t, 1);
    CHECK(c.line == 1 && c.col == 2);
    c = lc(m, u, 2);
    CHECK(c.line == 1 && c.col == 3);
    srcmap_free(m);
}

static void t_files(void) {
    char pa[] = "a.craft", pb[] = "b.craft";
    char ta[] = "hello\n", tb[] = "wor\0ld";
    SrcMap *m = srcmap_new();
    FileId a = srcmap_add(m, pa, ta, 6);
    FileId b = srcmap_add(m, pb, tb, 6);
    CHECK(a == 0);
    CHECK(b == 1);
    memset(pa, 'z', 4);
    memset(ta, 'z', 6);
    memset(tb, 'z', 6);
    CHECK_EQ_STR(srcmap_path(m, a), "a.craft");
    CHECK_EQ_STR(srcmap_path(m, b), "b.craft");
    size_t n = 0;
    const char *s = srcmap_text(m, a, &n);
    CHECK(n == 6);
    CHECK(memcmp(s, "hello\n", 6) == 0);
    CHECK(s[6] == '\0');
    s = srcmap_text(m, b, &n);
    CHECK(n == 6);
    CHECK(memcmp(s, "wor\0ld", 6) == 0);
    CHECK(s[6] == '\0');
    srcmap_free(m);
}

static void t_many(void) {
    enum { N = 1000 };
    static char buf[2 * N];
    for (int i = 0; i < N; i++) {
        buf[2 * i] = 'x';
        buf[2 * i + 1] = '\n';
    }
    SrcMap *m = srcmap_new();
    FileId f = srcmap_add(m, "m.craft", buf, sizeof buf);
    uint32_t ks[] = { 0, 1, 7, 250, 499, 500, 501, 998, 999 };
    for (size_t i = 0; i < sizeof ks / sizeof ks[0]; i++) {
        LineCol c = lc(m, f, 2 * ks[i]);
        CHECK(c.line == ks[i] + 1);
        CHECK(c.col == 1);
        c = lc(m, f, 2 * ks[i] + 1);
        CHECK(c.line == ks[i] + 1);
        CHECK(c.col == 2);
    }
    LineCol c = lc(m, f, 2 * N);
    CHECK(c.line == N + 1 && c.col == 1);
    srcmap_free(m);
}

int main(void) {
    t_empty();
    t_nonl();
    t_lines();
    t_crlf();
    t_cr_edges();
    t_tab_utf8();
    t_files();
    t_many();
    srcmap_free(NULL);
    TEST_MAIN_END()
}
