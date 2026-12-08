#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("if x { return 1; } else { return 2; }", PC_STMT,
               "if\n"
               "  cond: ident \"x\"\n"
               "  then: block\n"
               "    stmts:\n"
               "      - return\n"
               "        value: int \"1\" =1\n"
               "  else: block\n"
               "    stmts:\n"
               "      - return\n"
               "        value: int \"2\" =2\n");
    CHECK_DUMP("match x { 1 => 2, _ => 3 }", PC_EXPR,
               "match\n"
               "  scrutinee: ident \"x\"\n"
               "  arms:\n"
               "    - arm +expr-arm\n"
               "      pattern: pat-lit\n"
               "        lit: int \"1\" =1\n"
               "      body: int \"2\" =2\n"
               "    - arm +default +expr-arm\n"
               "      body: int \"3\" =3\n");
    CHECK_DUMP("while x { }", PC_STMT,
               "while\n"
               "  cond: ident \"x\"\n"
               "  body: block\n");
    CHECK_DUMP("defer { f(); }", PC_STMT,
               "defer\n"
               "  body: block\n"
               "    stmts:\n"
               "      - expr-stmt\n"
               "        expr: call\n"
               "          callee: ident \"f\"\n");
    CHECK_DUMP("enum E: u8 { A = 0, B }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - enum \"E\"\n"
               "      underlying: path \"u8\"\n"
               "        segments:\n"
               "          - ident \"u8\"\n"
               "      variants:\n"
               "        - variant \"A\"\n"
               "          value: int \"0\" =0\n"
               "        - variant \"B\"\n");
    CHECK_DUMP("type T = i32;\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - type-alias \"T\"\n"
               "      type: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n");

    CHECK(parse_err("if x { ", PC_STMT, &code, &line, &col));
    CHECK_EQ_INT(code, 114);

    TEST_MAIN_END()
}
