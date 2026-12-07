#include "arena.h"
#include "harness.h"
#include <stdint.h>
#include <string.h>

static bool zeroed(const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (p[i])
            return false;
    return true;
}

static void test_mixed(void) {
    Arena *a = arena_new();
    for (int i = 0; i < 1000; i++) {
        size_t n = i % 10 == 0 ? 0 : (size_t)(i % 97 + 1);
        unsigned char *p = arena_alloc(a, n);
        CHECK((uintptr_t)p % 16 == 0);
        CHECK(zeroed(p, n));
        memset(p, 0xa5, n);
    }
    arena_free(a);
}

static void test_overlap(void) {
    Arena *a = arena_new();
    unsigned char *first = arena_alloc(a, 100);
    for (int i = 0; i < 100; i++)
        first[i] = (unsigned char)(i + 1);
    for (int i = 0; i < 5000; i++) {
        unsigned char *p = arena_alloc(a, (size_t)(i % 200 + 1));
        memset(p, 0xff, (size_t)(i % 200 + 1));
    }
    bool ok = true;
    for (int i = 0; i < 100; i++)
        if (first[i] != (unsigned char)(i + 1))
            ok = false;
    CHECK(ok);
    arena_free(a);
}

static void test_big(void) {
    Arena *a = arena_new();
    size_t n = (size_t)1 << 20;
    unsigned char *p = arena_alloc(a, n);
    CHECK(p != NULL);
    CHECK((uintptr_t)p % 16 == 0);
    CHECK(p[0] == 0);
    CHECK(p[n / 2] == 0);
    CHECK(p[n - 1] == 0);
    memset(p, 0x7e, n);
    unsigned char *q = arena_alloc(a, 24);
    CHECK(q != NULL);
    CHECK((uintptr_t)q % 16 == 0);
    CHECK(zeroed(q, 24));
    memset(q, 0x11, 24);
    CHECK(p[n - 1] == 0x7e);
    arena_free(a);
}

static void test_strndup(void) {
    Arena *a = arena_new();
    char *s = arena_strndup(a, "hello world", 5);
    CHECK_EQ_STR(s, "hello");
    CHECK(s[5] == '\0');
    char *t = arena_strndup(a, "a\0b", 3);
    CHECK(memcmp(t, "a\0b", 3) == 0);
    CHECK(t[3] == '\0');
    char *e = arena_strndup(a, "xyz", 0);
    CHECK(e[0] == '\0');
    arena_free(a);
}

static void test_used(void) {
    Arena *a = arena_new();
    CHECK(arena_used(a) == 0);
    arena_alloc(a, 1);
    CHECK(arena_used(a) == 16);
    arena_alloc(a, 17);
    CHECK(arena_used(a) == 48);
    size_t prev = arena_used(a);
    bool mono = true;
    for (int i = 0; i < 300; i++) {
        arena_alloc(a, (size_t)(i * 37 % 500));
        size_t u = arena_used(a);
        if (u < prev)
            mono = false;
        prev = u;
    }
    arena_alloc(a, (size_t)1 << 20);
    CHECK(arena_used(a) >= prev);
    CHECK(mono);
    arena_free(a);
}

static void test_edges(void) {
    Arena *a = arena_new();
    unsigned char *p1 = arena_alloc(a, 16);
    unsigned char *big = arena_alloc(a, (size_t)1 << 20);
    unsigned char *p2 = arena_alloc(a, 16);
    CHECK(big != NULL);
    CHECK(p2 == p1 + 16);
    arena_free(a);

    a = arena_new();
    unsigned char *f = arena_alloc(a, 65536);
    CHECK(f != NULL);
    CHECK((uintptr_t)f % 16 == 0);
    CHECK(zeroed(f, 65536));
    memset(f, 0x5a, 65536);
    unsigned char *g = arena_alloc(a, 16);
    CHECK(g != NULL);
    CHECK((uintptr_t)g % 16 == 0);
    CHECK(zeroed(g, 16));
    CHECK(f[65535] == 0x5a);
    arena_free(a);

    a = arena_new();
    char *e = arena_strndup(a, NULL, 0);
    CHECK(e != NULL);
    CHECK(e[0] == '\0');
    arena_free(a);
}

int main(void) {
    test_mixed();
    test_edges();
    test_overlap();
    test_big();
    test_strndup();
    test_used();
    arena_free(NULL);
    TEST_MAIN_END()
}
