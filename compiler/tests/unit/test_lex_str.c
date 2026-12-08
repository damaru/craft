#include "harness.h"
#include "lexfix.h"

int main(void) {
    Fix f;

    fix_open(&f, "\"a\\nb\"");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_STRING);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "a\nb");
    fix_close(&f);

    fix_open(&f, "'x'");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_CHAR);
    CHECK_EQ_U64(f.toks.v[0].val, 'x');
    fix_close(&f);

    fix_open(&f, "'\\n' '\\x41'");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_U64(f.toks.v[0].val, '\n');
    CHECK_EQ_U64(f.toks.v[1].val, 'A');
    fix_close(&f);

    fix_open(&f, "r\"a\\nb\"");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_STRING);
    CHECK(f.toks.v[0].flags & TF_RAW);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "a\\nb");
    fix_close(&f);

    fix_open(&f, "r#\"a\"b\"#");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "a\"b");
    fix_close(&f);

    fix_open(&f, "r\"a\r\nb\"");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "a\nb");
    fix_close(&f);

    fix_open(&f, "\"abc");
    CHECK_EQ_INT(f.nerr, 1);
    fix_close(&f);

    fix_open(&f, "r#\"abc\"");
    CHECK_EQ_INT(f.nerr, 1);
    fix_close(&f);

    fix_open(&f, "\"a\\qb\"");
    CHECK_EQ_INT(f.nerr, 1);
    fix_close(&f);

    fix_open(&f, "r foo");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_IDENT);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "r");
    fix_close(&f);

    TEST_MAIN_END()
}
