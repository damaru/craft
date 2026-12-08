#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("1 + 2", PC_EXPR,
               "binary add\n"
               "  lhs: int \"1\" =1\n"
               "  rhs: int \"2\" =2\n");
    CHECK_DUMP("a.f(x)", PC_EXPR,
               "call\n"
               "  callee: dot \"f\"\n"
               "    base: ident \"a\"\n"
               "  args:\n"
               "    - ident \"x\"\n");
    CHECK_DUMP("1 * 2 + 3", PC_EXPR,
               "binary add\n"
               "  lhs: binary mul\n"
               "    lhs: int \"1\" =1\n"
               "    rhs: int \"2\" =2\n"
               "  rhs: int \"3\" =3\n");
    CHECK_DUMP("(1)", PC_EXPR, "int \"1\" =1 +paren\n");
    CHECK_DUMP("-x", PC_EXPR,
               "unary neg\n"
               "  operand: ident \"x\"\n");
    CHECK_DUMP("[1, 2]", PC_EXPR,
               "array\n"
               "  elems:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");
    CHECK_DUMP("i32", PC_TYPE, "path \"i32\"\n  segments:\n    - ident \"i32\"\n");
    CHECK_DUMP("[i32]", PC_TYPE, "ty-slice\n  elem: path \"i32\"\n    segments:\n      - ident \"i32\"\n");

    CHECK(parse_err("1 +", PC_EXPR, &code, &line, &col));
    CHECK_EQ_INT(code, 114);
    CHECK(parse_err("[i32", PC_TYPE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);

    TEST_MAIN_END()
}
