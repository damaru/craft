#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("quote { $x + 1 }", PC_EXPR,
               "quote\n"
               "  body: toktree\n");
    CHECK_DUMP("when (true) { const a: i32 = 1; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - when item\n"
               "      cond: bool =1\n"
               "      then: block\n"
               "        stmts:\n"
               "          - let const\n"
               "            binder: pat-bind \"a\"\n"
               "            type: path \"i32\"\n"
               "              segments:\n"
               "                - ident \"i32\"\n"
               "            init: int \"1\" =1\n");
    CHECK_DUMP("Vec(i32)", PC_TYPE,
               "ty-app\n"
               "  head: path \"Vec\"\n"
               "    segments:\n"
               "      - ident \"Vec\"\n"
               "  args:\n"
               "    - path \"i32\"\n"
               "      segments:\n"
               "        - ident \"i32\"\n");
    CHECK_DUMP("[3]i32", PC_TYPE,
               "ty-array\n"
               "  len: int \"3\" =3\n"
               "  elem: path \"i32\"\n"
               "    segments:\n"
               "      - ident \"i32\"\n");

    CHECK(parse_err("const t: i32 = $x;\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 103);
    CHECK(parse_err("quote { ", PC_EXPR, &code, &line, &col));
    CHECK_EQ_INT(code, 104);
    /* A bare statement-list splice needs no semicolon before the next
       statement, and a final pure splice still reads as the block tail. */
    CHECK_EQ_INT(parse_nerr("{ $x const k: i32 = 1; $y }", PC_BLOCK), 0);
    CHECK_EQ_INT(parse_nerr("{ $x }", PC_BLOCK), 0);

    TEST_MAIN_END()
}
