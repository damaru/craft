#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("(x: i32) -> i32 => x", PC_EXPR,
               "closure\n"
               "  result: path \"i32\"\n"
               "    segments:\n"
               "      - ident \"i32\"\n"
               "  body: ident \"x\"\n"
               "  params:\n"
               "    - param \"x\"\n"
               "      type: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n");
    CHECK_DUMP("(x) use [&y, ^z] => x", PC_EXPR,
               "closure +has-captures\n"
               "  body: ident \"x\"\n"
               "  params:\n"
               "    - param \"x\"\n"
               "  captures:\n"
               "    - capture \"y\" ref\n"
               "    - capture \"z\" mut\n");
    CHECK_DUMP("f(1, 2)", PC_EXPR,
               "call\n"
               "  callee: ident \"f\"\n"
               "  args:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");
    CHECK_DUMP("(1, 2)", PC_EXPR,
               "tuple\n"
               "  elems:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");

    CHECK(parse_err("(x) => ", PC_EXPR, &code, &line, &col));
    CHECK_EQ_INT(code, 114);

    TEST_MAIN_END()
}
