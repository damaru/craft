#include "harness.h"
#include "lexfix.h"

int main(void) {
    Fix f;

    fix_open(&f, "fn x _ _x 1");
    CHECK_EQ_INT(f.toks.n, 6);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_KW);
    CHECK_EQ_INT(f.toks.v[0].id, KW_FN);
    CHECK_EQ_INT(f.toks.v[1].kind, TK_IDENT);
    CHECK_EQ_INT(f.toks.v[2].kind, TK_UNDERSCORE);
    CHECK_EQ_INT(f.toks.v[3].kind, TK_IDENT);
    CHECK_EQ_INT(f.toks.v[4].kind, TK_INT);
    CHECK_EQ_INT(f.toks.v[5].kind, TK_EOF);
    CHECK_EQ_INT(f.nerr, 0);
    fix_close(&f);

    CHECK_EQ_INT(KW_COUNT - 1, 39);
    for (Kw k = 1; k < KW_COUNT; k++) {
        const char *name = kw_name(k);
        CHECK(kw_lookup(name, strlen(name)) == k);
    }
    CHECK_EQ_INT(kw_lookup("notakeyword", 11), KW_NONE);

    fix_open(&f, "a ..= b .. c . d");
    CHECK_EQ_INT(f.toks.n, 8);
    CHECK_EQ_INT(f.toks.v[1].id, P_DOTDOTEQ);
    CHECK_EQ_INT(f.toks.v[3].id, P_DOTDOT);
    CHECK_EQ_INT(f.toks.v[5].id, P_DOT);
    fix_close(&f);

    fix_open(&f, "a // comment\nb /* c */ d");
    CHECK_EQ_INT(f.toks.n, 4);
    CHECK_EQ_INT(f.nerr, 0);
    fix_close(&f);

    fix_open(&f, "\xEF\xBB\xBF" "a");
    CHECK_EQ_INT(f.toks.n, 2);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_IDENT);
    CHECK_EQ_INT(f.toks.v[0].lo, 3);
    fix_close(&f);

    fix_open(&f, "a\r\nb");
    CHECK_EQ_INT(f.toks.v[1].kind, TK_IDENT);
    CHECK_EQ_INT(srcmap_linecol(f.map, (Pos){ f.file, f.toks.v[1].lo }).line, 2);
    fix_close(&f);

    fix_open(&f, "$ #");
    CHECK_EQ_INT(f.nerr, 2);
    fix_close(&f);

    fix_open(&f, "@");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_INT(f.toks.v[0].id, P_AT);
    fix_close(&f);

    TEST_MAIN_END()
}
