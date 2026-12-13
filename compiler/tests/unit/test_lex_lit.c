#include "harness.h"
#include "lexfix.h"

#include <string.h>

/* Lexer edge cases the syntax triage named (SY-M1..M3).  Two accepted forms
 * were only observable through the decoded value, so they are checked here
 * rather than through `check`. */

static void duration_suffix(void) {
    Fix f;

    fix_open(&f, "10s 250ms 2m 1h");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_INT(f.toks.n, 5);          /* four tokens and EOF */
    for (size_t i = 0; i + 1 < f.toks.n; i++)
        CHECK_EQ_INT(f.toks.v[i].kind, TK_DURATION);
    if (f.toks.n == 5) {
        CHECK_EQ_U64(f.toks.v[0].val, 10000);
        CHECK_EQ_U64(f.toks.v[1].val, 250);
        CHECK_EQ_U64(f.toks.v[2].val, 120000);
        CHECK_EQ_U64(f.toks.v[3].val, 3600000);
    }
    fix_close(&f);

    /* A longer word is not a duration: `10sec` is the number 10 followed by
     * an identifier, and the number reports E101. */
    fix_open(&f, "10sec");
    CHECK(f.nerr > 0);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_INT);
    CHECK_EQ_U64(f.toks.v[0].val, 10);
    fix_close(&f);
}

static void empty_char(void) {
    Fix f;

    fix_open(&f, "''");
    CHECK(f.nerr > 0);
    fix_close(&f);

    fix_open(&f, "'a'");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_CHAR);
    CHECK_EQ_U64(f.toks.v[0].val, 'a');
    fix_close(&f);
}

static void unicode_escape_digits(void) {
    Fix f;

    fix_open(&f, "'\\u{}'");
    CHECK(f.nerr > 0);
    fix_close(&f);

    fix_open(&f, "'\\u{1F600}'");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_U64(f.toks.v[0].val, 0x1F600);
    fix_close(&f);
}

static void base_prefix_digits(void) {
    Fix f;

    fix_open(&f, "0x_");
    CHECK(f.nerr > 0);
    fix_close(&f);

    fix_open(&f, "0x_FF");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_U64(f.toks.v[0].val, 0xFF);
    fix_close(&f);
}

static void hex_escape_is_a_byte(void) {
    Fix f;
    size_t len = 0;
    const char *bytes;

    /* A str holds bytes (§4.4, Q14): \xff is the byte 0xff, not U+00FF
     * re-encoded as two bytes. */
    fix_open(&f, "\"\\xff\"");
    CHECK_EQ_INT(f.nerr, 0);
    CHECK_EQ_INT(f.toks.v[0].kind, TK_STRING);
    bytes = intern_str(f.in, f.toks.v[0].sym, &len);
    CHECK(bytes != NULL);
    CHECK_EQ_INT(len, 1);
    if (bytes && len == 1)
        CHECK_EQ_INT((unsigned char)bytes[0], 0xff);
    fix_close(&f);

    /* A non-ASCII source byte stays what the file contains. */
    fix_open(&f, "\"é\"");
    CHECK_EQ_INT(f.nerr, 0);
    bytes = intern_str(f.in, f.toks.v[0].sym, &len);
    CHECK(bytes != NULL);
    CHECK_EQ_INT(len, 2);
    if (bytes && len == 2) {
        CHECK_EQ_INT((unsigned char)bytes[0], 0xc3);
        CHECK_EQ_INT((unsigned char)bytes[1], 0xa9);
    }
    fix_close(&f);
}

int main(void) {
    duration_suffix();
    empty_char();
    unicode_escape_digits();
    base_prefix_digits();
    hex_escape_is_a_byte();
    TEST_MAIN_END()
}
