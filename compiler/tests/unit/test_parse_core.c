#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("", PC_FILE, "file\n");
    CHECK_DUMP("\n\n  \n", PC_FILE, "file\n");
    CHECK_DUMP("// only a comment\n", PC_FILE, "file\n");

    CHECK_DUMP("\"abc", PC_FILE, "");
    CHECK(parse_err("\"abc", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 100);

    CHECK(parse_err("x", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);
    CHECK_EQ_INT(line, 1);

    TEST_MAIN_END()
}
