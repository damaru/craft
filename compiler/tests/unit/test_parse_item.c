#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("fn main() -> i32 { return 0; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"main\"\n"
               "      result: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - return\n"
               "            value: int \"0\" =0\n");
    CHECK_DUMP("pub const n: i32 = 3;\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - const \"n\" +pub\n"
               "      type: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n"
               "      init: int \"3\" =3\n");
    CHECK_DUMP("struct P { x: i32, y: i32 }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - struct \"P\"\n"
               "      fields:\n"
               "        - field \"x\"\n"
               "          type: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n"
               "        - field \"y\"\n"
               "          type: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n");

    CHECK(parse_err("fn () {}\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);
    CHECK(parse_err("fn f() -> { }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);

    TEST_MAIN_END()
}
