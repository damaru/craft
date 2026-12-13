#include "harness.h"
#include "strbuf.h"

int main(void) {
    Sb b;
    char big[5000];

    sb_init(&b);
    CHECK_EQ_INT(sb_len(&b), 0);
    CHECK_EQ_STR(sb_str(&b), "");

    sb_puts(&b, "ab");
    sb_putc(&b, 'c');
    sb_printf(&b, "%d%s", 42, "!");
    CHECK_EQ_STR(sb_str(&b), "abc42!");
    CHECK_EQ_INT(sb_len(&b), 6);

    for (size_t i = 0; i < sizeof big - 1; i++)
        big[i] = 'z';
    big[sizeof big - 1] = 0;
    sb_clear(&b);
    sb_puts(&b, big);
    CHECK_EQ_INT(sb_len(&b), sizeof big - 1);
    CHECK_EQ_STR(sb_str(&b), big);

    sb_clear(&b);
    sb_puts(&b, "abc");
    sb_putn(&b, "x\0y", 3);
    CHECK_EQ_INT(sb_len(&b), 6);
    CHECK(sb_str(&b)[3] == 'x');
    CHECK(sb_str(&b)[4] == 0);
    CHECK(sb_str(&b)[5] == 'y');

    sb_clear(&b);
    CHECK_EQ_INT(sb_len(&b), 0);
    sb_puts(&b, "again");
    CHECK_EQ_STR(sb_str(&b), "again");

    /* A zero-length write from a NULL source is a no-op that still leaves the
       buffer NUL-terminated: memcpy(dst, NULL, 0) is undefined, and an empty
       slice's pointer is NULL. */
    sb_putn(&b, NULL, 0);
    CHECK_EQ_INT(sb_len(&b), 5);
    CHECK_EQ_STR(sb_str(&b), "again");
    sb_clear(&b);
    sb_putn(&b, NULL, 0);
    CHECK_EQ_INT(sb_len(&b), 0);
    CHECK_EQ_STR(sb_str(&b), "");

    sb_free(&b);
    CHECK(b.p == NULL);
    CHECK_EQ_INT(sb_len(&b), 0);

    TEST_MAIN_END()
}
