#include "harness.h"
#include "lexfix.h"

int main(void) {
    Fix f;

    fix_open(&f, "42 0x1f 0b101 0o17 1_000");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_U64(f.toks.v[0].val, 42);
    CHECK_EQ_U64(f.toks.v[1].val, 31);
    CHECK_EQ_U64(f.toks.v[2].val, 5);
    CHECK_EQ_U64(f.toks.v[3].val, 15);
    CHECK_EQ_U64(f.toks.v[4].val, 1000);
    fix_close(&f);

    fix_open(&f, "3.5 1e3");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_FLOAT);
    CHECK_EQ_STR(node_text(f.ast, f.toks.v[0].sym), "3.5");
    CHECK_EQ_INT(f.toks.v[1].kind, TK_FLOAT);
    fix_close(&f);

    fix_open(&f, "t.0.1");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_IDENT);
    CHECK_EQ_INT(f.toks.v[1].id, P_DOT);
    CHECK_EQ_INT(f.toks.v[2].kind, TK_INT);
    CHECK_EQ_U64(f.toks.v[2].val, 0);
    CHECK_EQ_INT(f.toks.v[3].id, P_DOT);
    CHECK_EQ_INT(f.toks.v[4].kind, TK_INT);
    CHECK_EQ_U64(f.toks.v[4].val, 1);
    fix_close(&f);

    fix_open(&f, "0..n");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_INT);
    CHECK_EQ_INT(f.toks.v[1].id, P_DOTDOT);
    CHECK_EQ_INT(f.toks.v[2].kind, TK_IDENT);
    fix_close(&f);

    fix_open(&f, "10ms 2s 3m 1h");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_U64(f.toks.v[0].val, 10);
    CHECK_EQ_U64(f.toks.v[1].val, 2000);
    CHECK_EQ_U64(f.toks.v[2].val, 180000);
    CHECK_EQ_U64(f.toks.v[3].val, 3600000);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_DURATION);
    fix_close(&f);

    fix_open(&f, "1abc");
    CHECK_EQ_INT(f.nerr, 1);
    fix_close(&f);

    fix_open(&f, "999999999999999999999999999s");
    CHECK_EQ_INT(f.nerr, 1);
    fix_close(&f);

    fix_open(&f, "18446744073709551616");
    CHECK_EQ_INT(f.toks.v[0].kind, TK_INT);
    CHECK(f.toks.v[0].flags & TF_BIGINT);
    fix_close(&f);

    TEST_MAIN_END()
}
