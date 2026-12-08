#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "json.h"
#include <stdlib.h>

static char *render(void (*fn)(FILE *, const char *), const char *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    fn(f, s);
    fclose(f);
    return buf;
}

int main(void) {
    char *s;
    const char invalid[] = { (char)0xff, (char)0xfe, 0 };

    s = render(json_escape, "plain");
    CHECK_EQ_STR(s, "plain");
    free(s);

    s = render(json_escape, "a\"b\\c");
    CHECK_EQ_STR(s, "a\\\"b\\\\c");
    free(s);

    s = render(json_escape, "a\nb\tc\rd");
    CHECK_EQ_STR(s, "a\\nb\\tc\\rd");
    free(s);

    s = render(json_escape, "\x01\x1f");
    CHECK_EQ_STR(s, "\\u0001\\u001f");
    free(s);

    s = render(json_escape, "\xc3\xa9");
    CHECK_EQ_STR(s, "\xc3\xa9");
    free(s);

    s = render(json_escape, invalid);
    CHECK_EQ_STR(s, "\\ufffd\\ufffd");
    free(s);

    s = render(json_str, "x\"y");
    CHECK_EQ_STR(s, "\"x\\\"y\"");
    free(s);

    s = render(json_str, "");
    CHECK_EQ_STR(s, "\"\"");
    free(s);

    TEST_MAIN_END()
}
