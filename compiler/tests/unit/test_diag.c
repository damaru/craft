#define _POSIX_C_SOURCE 200809L
#include "diag.h"
#include "srcmap.h"
#include "harness.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *render(Diags *d, bool json) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, json);
    fclose(f);
    return buf;
}

static size_t count_nl(const char *s) {
    size_t n = 0;

    for (; *s; s++)
        n += *s == '\n';
    return n;
}

int main(void) {
    SrcMap *m = srcmap_new();
    FileId fa = srcmap_add(m, "a.craft", "ab\ncd\n", 6);
    FileId fb = srcmap_add(m, "b.craft", "x\n", 2);
    Diags *d;
    char *s;

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 2, (Pos){fb, 0}, "second file");
    diag_add(d, SEV_ERROR, 3, (Pos){fa, 3}, "line two");
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 0}, "first");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: error: E001: first\n"
                    "a.craft:2:1: error: E003: line two\n"
                    "b.craft:1:1: error: E002: second file\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 9, (Pos){fa, 4}, "C");
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 1}, "A");
    diag_add(d, SEV_ERROR, 2, (Pos){fa, 1}, "B");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:2: error: E001: A\n"
                    "a.craft:1:2: error: E002: B\n"
                    "a.craft:2:2: error: E009: C\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 5, (Pos){fa, 1}, "same");
    diag_add(d, SEV_ERROR, 4, (Pos){fa, 1}, "same");
    diag_add(d, SEV_ERROR, 3, (Pos){fa, 1}, "same");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:2: error: E005: same\n"
                    "a.craft:1:2: error: E004: same\n"
                    "a.craft:1:2: error: E003: same\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_WARNING, 42, (Pos){fa, 0}, "w");
    diag_add(d, SEV_NOTE, 7, (Pos){fa, 1}, "n");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: warning: E042: w\n"
                    "a.craft:1:2: note: E007: n\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 0}, "got %d and %s", 5, "x");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: error: E001: got 5 and x\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 4}, "%s", "q\"b\\s\nn\tt\x01z");
    s = render(d, true);
    CHECK_EQ_STR(s, "{\"code\":\"E001\",\"severity\":\"error\",\"message\":\"q\\\"b\\\\s\\nn\\tt\\u0001z\","
                     "\"span\":{\"file\":\"a.craft\",\"line\":2,\"col\":2},\"notes\":[],\"fix\":null}\n");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_WARNING, 12, (Pos){fb, 0}, "r\rx");
    diag_add(d, SEV_NOTE, 3, (Pos){fa, 0}, "plain");
    diag_add(d, SEV_ERROR, 100, (Pos){fa, 3}, "three");
    s = render(d, true);
    CHECK(count_nl(s) == 3);
    CHECK(strncmp(s, "{\"code\":\"E003\",\"severity\":\"note\",\"message\":\"plain\"", 50) == 0);
    CHECK(strstr(s, "{\"code\":\"E100\",\"severity\":\"error\",\"message\":\"three\","
                    "\"span\":{\"file\":\"a.craft\",\"line\":2,\"col\":1},\"notes\":[],\"fix\":null}\n") != NULL);
    CHECK(strstr(s, "{\"code\":\"E012\",\"severity\":\"warning\",\"message\":\"r\\rx\","
                    "\"span\":{\"file\":\"b.craft\",\"line\":1,\"col\":1},\"notes\":[],\"fix\":null}\n") != NULL);
    free(s);
    diags_free(d);

    d = diags_new(m);
    CHECK(diags_count(d, SEV_ERROR) == 0);
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 0}, "e1");
    diag_add(d, SEV_WARNING, 2, (Pos){fa, 0}, "w1");
    diag_add(d, SEV_ERROR, 3, (Pos){fa, 0}, "e2");
    CHECK(diags_count(d, SEV_ERROR) == 2);
    CHECK(diags_count(d, SEV_WARNING) == 1);
    CHECK(diags_count(d, SEV_NOTE) == 0);
    diags_free(d);

    {
        SrcMap *m2 = srcmap_new();
        FileId fq = srcmap_add(m2, "a\"b\\c.craft", "x\n", 2);

        d = diags_new(m2);
        diag_add(d, SEV_ERROR, 1, (Pos){fq, 0}, "p");
        s = render(d, true);
        CHECK(strstr(s, "\"file\":\"a\\\"b\\\\c.craft\"") != NULL);
        free(s);
        diags_free(d);
        srcmap_free(m2);
    }

    {
        static const struct { const char *in, *out; } u[] = {
            { "x\xffy", "\"message\":\"x\\ufffdy\"" },
            { "\xc3", "\"message\":\"\\ufffd\"" },
            { "\xc3\xa9", "\"message\":\"\xc3\xa9\"" },
            { "\xed\xa0\x80", "\"message\":\"\\ufffd\\ufffd\\ufffd\"" },
            { "\xc0\xaf", "\"message\":\"\\ufffd\\ufffd\"" },
            { "\xe0\x80\x80", "\"message\":\"\\ufffd\\ufffd\\ufffd\"" },
            { "\xf0\x9f\x98\x80", "\"message\":\"\xf0\x9f\x98\x80\"" },
            { "\xf4\x90\x80\x80", "\"message\":\"\\ufffd\\ufffd\\ufffd\\ufffd\"" },
            { "\xe2\x82", "\"message\":\"\\ufffd\\ufffd\"" },
        };

        for (size_t i = 0; i < sizeof u / sizeof u[0]; i++) {
            d = diags_new(m);
            diag_add(d, SEV_ERROR, 1, (Pos){fa, 0}, "%s", u[i].in);
            s = render(d, true);
            CHECK(strstr(s, u[i].out) != NULL);
            free(s);
            diags_free(d);
        }
    }

    d = diags_new(m);
    s = render(d, false);
    CHECK_EQ_STR(s, "");
    free(s);
    s = render(d, true);
    CHECK_EQ_STR(s, "");
    free(s);
    diags_free(d);

    d = diags_new(m);
    diag_add(d, SEV_ERROR, 2, (Pos){fa, 4}, "later");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:2:2: error: E002: later\n");
    free(s);
    diag_add(d, SEV_ERROR, 1, (Pos){fa, 0}, "earlier");
    s = render(d, false);
    CHECK_EQ_STR(s, "a.craft:1:1: error: E001: earlier\n"
                    "a.craft:2:2: error: E002: later\n");
    free(s);
    diags_free(d);

    diags_free(NULL);
    srcmap_free(m);
    TEST_MAIN_END()
}
