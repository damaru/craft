#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    CHECK_DUMP("fn bad() { const x: i32 = ; }\nfn good() { return; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"bad\"\n"
               "      body: block\n"
               "    - fn \"good\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - return\n");
    CHECK_DUMP("fn f() { const x: i32 = ; const y: i32 = 1; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"f\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - let const\n"
               "            binder: pat-bind \"y\"\n"
               "            type: path \"i32\"\n"
               "              segments:\n"
               "                - ident \"i32\"\n"
               "            init: int \"1\" =1\n");
    CHECK_DUMP("[1, 2, ..]", PC_EXPR,
               "array +zero-fill\n"
               "  elems:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");
    CHECK_DUMP("[1,]", PC_EXPR,
               "array\n"
               "  elems:\n"
               "    - int \"1\" =1\n");

    CHECK(parse_err("fn bad() { const x: i32 = ; }\nfn good() { }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);
    CHECK_EQ_INT(line, 1);

    TEST_MAIN_END()
}
