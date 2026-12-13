#include "intern.h"
#include "harness.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 10000

static void basic(void) {
    Interner *in = intern_new();
    CHECK(intern_count(in) == 0);
    Sym a = intern(in, "foo", 3);
    Sym b = intern(in, "foo", 3);
    Sym c = intern(in, "fop", 3);
    Sym d = intern(in, "fo", 2);
    CHECK(a != 0 && b != 0 && c != 0 && d != 0);
    CHECK(a == b);
    CHECK(a != c);
    CHECK(a != d);
    CHECK(c != d);
    CHECK(intern_count(in) == 3);
    CHECK(intern(in, "foobar", 3) == a);
    CHECK(intern_count(in) == 3);
    intern_free(in);
}

static void nul(void) {
    Interner *in = intern_new();
    Sym x = intern(in, "a\0b", 3);
    Sym y = intern(in, "a\0c", 3);
    Sym z = intern(in, "a", 1);
    CHECK(x != 0 && y != 0 && z != 0);
    CHECK(x != y);
    CHECK(x != z);
    CHECK(y != z);
    CHECK(intern(in, "a\0b", 3) == x);
    size_t len = 99;
    const char *p = intern_str(in, x, &len);
    CHECK(p != NULL);
    CHECK(len == 3);
    CHECK(memcmp(p, "a\0b", 3) == 0);
    CHECK(p[3] == 0);
    CHECK(intern_count(in) == 3);
    intern_free(in);
}

static void empty(void) {
    Interner *in = intern_new();
    Sym e = intern(in, "", 0);
    CHECK(e != 0);
    CHECK(intern(in, "", 0) == e);
    CHECK(intern(in, NULL, 0) == e);
    CHECK(intern(in, "x", 0) == e);
    size_t len = 99;
    const char *p = intern_str(in, e, &len);
    CHECK(p != NULL);
    CHECK(len == 0);
    if (p)
        CHECK_EQ_STR(p, "");
    CHECK(intern(in, "x", 1) != e);
    CHECK(intern_count(in) == 2);
    intern_free(in);
}

static void bad(void) {
    Interner *in = intern_new();
    Sym s = intern(in, "k", 1);
    CHECK(intern_str(in, 0, NULL) == NULL);
    CHECK(intern_str(in, 0xFFFFFFFFu, NULL) == NULL);
    CHECK(intern_str(in, s + 1, NULL) == NULL);
    size_t len = 7;
    CHECK(intern_str(in, 0, &len) == NULL);
    const char *p = intern_str(in, s, NULL);
    CHECK(p != NULL);
    if (p)
        CHECK_EQ_STR(p, "k");
    intern_free(in);
    intern_free(NULL);
}

static void many(void) {
    Interner *in = intern_new();
    Sym early = intern(in, "early", 5);
    const char *ep = intern_str(in, early, NULL);
    CHECK(early != 0 && ep != NULL);
    Sym *ids = malloc(N * sizeof *ids);
    unsigned char *seen = calloc(N + 2, 1);
    CHECK(ids != NULL && seen != NULL);
    char buf[32];
    for (int i = 0; i < N; i++) {
        int n = snprintf(buf, sizeof buf, "s%d", i);
        ids[i] = intern(in, buf, (size_t)n);
        CHECK(ids[i] != 0);
        CHECK(ids[i] <= N + 1);
        if (ids[i] != 0 && ids[i] <= N + 1) {
            CHECK(!seen[ids[i]]);
            seen[ids[i]] = 1;
        }
    }
    CHECK(intern_count(in) == N + 1);
    CHECK(!seen[early]);
    for (int i = 0; i < N; i++) {
        int n = snprintf(buf, sizeof buf, "s%d", i);
        CHECK(intern(in, buf, (size_t)n) == ids[i]);
        size_t len = 0;
        const char *p = intern_str(in, ids[i], &len);
        CHECK(p != NULL);
        CHECK(len == (size_t)n);
        if (p && len == (size_t)n) {
            CHECK(memcmp(p, buf, len) == 0);
            CHECK(p[len] == 0);
        }
    }
    CHECK(intern_count(in) == N + 1);
    CHECK(intern(in, "early", 5) == early);
    CHECK(intern_str(in, early, NULL) == ep);
    size_t len = 0;
    CHECK(intern_str(in, early, &len) == ep && len == 5);
    CHECK(memcmp(ep, "early", 5) == 0);
    free(ids);
    free(seen);
    intern_free(in);
}

/* A long shared prefix must not make two names the same symbol: the table
   compares the whole n bytes, not a prefix or a stored length that was
   truncated to uint32_t. */
static void long_prefix(void) {
    enum { LEN = 100000 };
    char *a = malloc(LEN + 1);
    char *b = malloc(LEN + 1);
    Interner *in = intern_new();
    Sym sa, sb;

    CHECK(a != NULL && b != NULL);
    memset(a, 'p', LEN);
    memcpy(b, a, LEN);
    a[LEN] = b[LEN] = 0;
    a[LEN - 1] = 'a';
    b[LEN - 1] = 'b';
    sa = intern(in, a, LEN);
    sb = intern(in, b, LEN);
    CHECK(sa != 0 && sb != 0);
    CHECK(sa != sb);
    CHECK(intern_count(in) == 2);
    CHECK(intern(in, a, LEN) == sa);
    size_t len = 0;
    const char *p = intern_str(in, sb, &len);
    CHECK(p != NULL);
    CHECK(len == LEN);
    if (p && len == LEN) {
        CHECK(p[LEN - 1] == 'b');
        CHECK(p[LEN] == 0);
    }
    free(a);
    free(b);
    intern_free(in);
}

int main(void) {
    basic();
    nul();
    empty();
    bad();
    many();
    long_prefix();
    TEST_MAIN_END()
}
