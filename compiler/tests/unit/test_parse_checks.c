#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK(parse_err("fn f() -> bool { return a < b < c; }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 106);
    CHECK(parse_err("fn f() -> i32 { return a & b | c; }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 108);
    CHECK(parse_err("const N: i32;\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 116);
    CHECK(parse_err("fn f(x: ...i32) { }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 117);
    CHECK_DUMP("comptime fn g(x: ...i32) { }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"g\" +ct\n"
               "      body: block\n"
               "      params:\n"
               "        - param \"x\" +rest\n"
               "          type: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n");

    TEST_MAIN_END()
}
