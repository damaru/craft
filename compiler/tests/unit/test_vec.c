#include "harness.h"
#include "vec.h"

typedef VEC(int) IntVec;

int main(void) {
    IntVec v = { 0 };

    CHECK_EQ_INT(v.n, 0);
    vec_push(&v, 1);
    vec_push(&v, 2);
    vec_push(&v, 3);
    CHECK_EQ_INT(vec_last(&v), 3);
    CHECK_EQ_INT(vec_pop(&v), 3);
    CHECK_EQ_INT(v.n, 2);
    vec_clear(&v);
    CHECK_EQ_INT(v.n, 0);

    for (int i = 0; i < 1000; i++)
        vec_push(&v, i);
    CHECK_EQ_INT(v.n, 1000);
    CHECK_EQ_INT(v.v[0], 0);
    CHECK_EQ_INT(v.v[999], 999);

    vec_reserve(&v, 5000);
    CHECK(v.cap >= v.n + 5000);
    vec_free(&v);
    CHECK(v.v == NULL);
    CHECK_EQ_INT(v.n, 0);

    TEST_MAIN_END()
}
