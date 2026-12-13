#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "parse_util.h"

int main(void) {
    int code = 0, line = 0, col = 0;

    /* The parser's contract (parser.h): every entry point returns NULL after
       reporting its syntax errors.  A recovered tree carries NK_ERROR nodes,
       and a caller that walks it reports nonsense about code that was never
       parsed (SY-C2), so there is nothing to dump for a file with an error. */
    CHECK_DUMP("fn bad() { const x: i32 = ; }\nfn good() { return; }\n", PC_FILE, "");

    /* Requirement 30: recovery still reports every error, not only the first.
       One bad item, one bad statement and one bad expression statement. */
    CHECK_EQ_INT(parse_nerr("fn a() { const x: i32 = ; }\nfn b() { const y: i32 = ; }\n",
                            PC_FILE), 2);
    CHECK_EQ_INT(parse_nerr("fn f() { const x: i32 = ; }\nfn g() { }\nstruct S { }\n",
                            PC_FILE), 1);

    /* A valid file is still a tree. */
    CHECK_DUMP("fn f(a: i32) -> i32 { const y: i32 = 1; return y; }\n", PC_FILE,
               "file\n"
               "  items:\n"
               "    - fn \"f\"\n"
               "      result: path \"i32\"\n"
               "        segments:\n"
               "          - ident \"i32\"\n"
               "      body: block\n"
               "        stmts:\n"
               "          - let const\n"
               "            binder: pat-bind \"y\"\n"
               "            type: path \"i32\"\n"
               "              segments:\n"
               "                - ident \"i32\"\n"
               "            init: int \"1\" =1\n"
               "          - return\n"
               "            value: ident \"y\"\n"
               "      params:\n"
               "        - param \"a\"\n"
               "          type: path \"i32\"\n"
               "            segments:\n"
               "              - ident \"i32\"\n");

    /* The token-stream entry point has the same contract, and it also
       requires the reading to consume the whole input. */
    CHECK_DUMP("[1, 2, ..]", PC_EXPR,
               "array +zero-fill\n"
               "  elems:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");
    CHECK_DUMP("[1,]", PC_EXPR,
               "array\n"
               "  elems:\n"
               "    - int \"1\" =1\n");
    CHECK_DUMP("1 2", PC_EXPR, "");
    CHECK_DUMP("f(1, 2)", PC_EXPR,
               "call\n"
               "  callee: ident \"f\"\n"
               "  args:\n"
               "    - int \"1\" =1\n"
               "    - int \"2\" =2\n");

    /* The nesting depth is part of the recovery state: a failed expression of
       depth N used to leave the counter at N, so the next statement started
       N levels down and a deep-but-legal expression after it reported
       "expression nested too deeply" (SY-H7). */
    {
        char buf[1024];
        size_t n = 0;
        int i;

        n += (size_t)snprintf(buf + n, sizeof buf - n, "fn f() -> i32 {\n    var a: i32 = ");
        for (i = 0; i < 100; i++)
            buf[n++] = '(';
        buf[n++] = '@';
        for (i = 0; i < 100; i++)
            buf[n++] = ')';
        n += (size_t)snprintf(buf + n, sizeof buf - n, ";\n    var b: i32 = ");
        for (i = 0; i < 100; i++)
            buf[n++] = '(';
        buf[n++] = '1';
        for (i = 0; i < 100; i++)
            buf[n++] = ')';
        n += (size_t)snprintf(buf + n, sizeof buf - n, ";\n    return b;\n}\n");
        CHECK(n < sizeof buf);
        CHECK_EQ_INT(parse_nerr(buf, PC_FILE), 1);      /* only the '@' error */
    }

    CHECK(parse_err("fn bad() { const x: i32 = ; }\nfn good() { }\n", PC_FILE, &code, &line, &col));
    CHECK_EQ_INT(code, 114);
    CHECK_EQ_INT(line, 1);

    TEST_MAIN_END()
}
