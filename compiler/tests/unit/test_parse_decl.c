#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("extern \"C\" { fn puts(s: i32) -> i32; type FILE; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - extern \"C\"\n"
               "      members:\n"
               "        - fn \"puts\" +foreign\n"
               "          result: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n"
               "          params:\n"
               "            - param \"s\"\n"
               "              type: path \"i32\"\n"
               "                segments:\n"
               "                  - ident \"i32\"\n"
               "        - foreign-type \"FILE\"\n");
    CHECK_DUMP("fn f(x: i32) -> i32 requires (x > 0) { return x; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"f\"\n"
               "      result: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - return\n"
               "            value: ident \"x\"\n"
               "      params:\n"
               "        - param \"x\"\n"
               "          type: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n"
               "      contracts:\n"
               "        - contract requires\n"
               "          expr: binary gt\n"
               "            lhs: ident \"x\"\n"
               "            rhs: int \"0\" =0\n");
    CHECK_DUMP("comptime fn twice() -> i32 { return 1; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"twice\" +ct\n"
               "      result: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - return\n"
               "            value: int \"1\" =1\n");
    CHECK_DUMP("test \"one\" { }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - test\n"
               "      name: string \"one\"\n"
               "      body: block\n");

    CHECK(parse_err("extern \"C\" { fn f(; }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 104);
    CHECK(parse_err("switch x { }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 109);
    CHECK(parse_err("fn f() { let x: i32 = 1; }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 113);

    TEST_MAIN_END()
}
