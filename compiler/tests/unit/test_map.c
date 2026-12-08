#include "harness.h"
#include "map.h"

static uint64_t const_hash(const void *k) {
    (void)k;
    return 0;
}

static bool ptr_eq(const void *a, const void *b) {
    return a == b;
}

static int order(Map *m, const void **keys, size_t n) {
    size_t it = 0;
    const void *k;
    size_t i = 0;

    while (map_next(m, &it, &k, NULL)) {
        if (i >= n || k != keys[i])
            return 0;
        i++;
    }
    return i == n;
}

int main(void) {
    Map *m = map_new_str();
    const void *k1 = "one", *k2 = "two", *k3 = "three";
    const void *want[3];
    size_t it;
    const void *k;
    void *v;

    map_put(m, k1, (void *)1);
    map_put(m, k2, (void *)2);
    map_put(m, k3, (void *)3);
    want[0] = k1; want[1] = k2; want[2] = k3;
    CHECK_EQ_INT(map_count(m), 3);
    CHECK(order(m, want, 3));

    map_put(m, k2, (void *)20);
    CHECK_EQ_INT((long)map_get(m, k2), 20);
    CHECK(order(m, want, 3));

    CHECK(map_del(m, k2));
    CHECK(!map_has(m, k2));
    CHECK_EQ_INT(map_count(m), 2);
    want[1] = k3;
    CHECK(order(m, want, 2));

    map_put(m, k2, (void *)22);
    CHECK_EQ_INT((long)map_get(m, k2), 22);
    want[0] = k1; want[1] = k3; want[2] = k2;
    CHECK(order(m, want, 3));

    map_free(m);

    m = map_new_ptr();
    for (long i = 0; i < 100000; i++)
        map_put(m, (const void *)(uintptr_t)(i + 10), (void *)i);
    CHECK_EQ_INT(map_count(m), 100000);
    CHECK_EQ_INT((long)map_get(m, (const void *)(uintptr_t)10), 0);
    CHECK_EQ_INT((long)map_get(m, (const void *)(uintptr_t)100009), 99999);
    it = 0;
    CHECK(map_next(m, &it, &k, &v));
    CHECK(k == (const void *)(uintptr_t)10);
    map_free(m);

    m = map_new_ptr();
    map_put(m, MAP_KEY(7), "seven");
    CHECK_EQ_STR(map_get(m, MAP_KEY(7)), "seven");
    CHECK(!map_has(m, MAP_KEY(8)));
    map_free(m);

    m = map_new(const_hash, ptr_eq);
    for (long i = 0; i < 100; i++)
        map_put(m, (const void *)(uintptr_t)i, (void *)(i * 2));
    CHECK_EQ_INT(map_count(m), 100);
    for (long i = 0; i < 100; i++)
        CHECK_EQ_INT((long)map_get(m, (const void *)(uintptr_t)i), i * 2);
    for (long i = 0; i < 100; i += 2)
        CHECK(map_del(m, (const void *)(uintptr_t)i));
    CHECK_EQ_INT(map_count(m), 50);
    for (long i = 1; i < 100; i += 2)
        CHECK_EQ_INT((long)map_get(m, (const void *)(uintptr_t)i), i * 2);
    map_free(m);

    TEST_MAIN_END()
}
