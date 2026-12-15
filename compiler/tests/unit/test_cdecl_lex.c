#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "sema/cdecl.h"

/* M2f f30: the C declaration lexer (cdecl_lex.c).

   The input is the preprocessed declaration text of a header: comments and
   macros are already gone, positions come from the `# 12 "file.h"` line
   markers.  What this file pins is what the parser above relies on: a
   `vector<int>>` header really gives one `>>` token, a stray quote inside a
   comment does not start a literal, a line marker restores the file and line
   of the header even when the path contains spaces, and a byte the lexer
   cannot use becomes a CTK_BAD token instead of an abort or a loop. */

typedef struct Lexed {
    Arena *ar;
    const CTok *t;
    uint32_t n;
} Lexed;

static Lexed lex_file(const char *src, const char *file) {
    Lexed l;

    l.ar = arena_new();
    l.n = 0;
    l.t = clex_run(l.ar, src, strlen(src), file, &l.n);
    return l;
}

static Lexed lex(const char *src) { return lex_file(src, "t.h"); }
static void lex_free(Lexed *l) { arena_free(l->ar); }

static bool tok_is(const Lexed *l, uint32_t i, CTokKind k, const char *spell) {
    if (i >= l->n || l->t[i].kind != k)
        return false;
    if (!spell)
        return true;
    return ctok_is(&l->t[i], spell);
}

/* ---------------------------------------------------------------- basics */

static void test_basic_tokens(void) {
    Lexed l = lex("int x;");

    CHECK_EQ_INT(l.n, 3);
    CHECK(tok_is(&l, 0, CTK_IDENT, "int"));
    CHECK(tok_is(&l, 1, CTK_IDENT, "x"));
    CHECK(tok_is(&l, 2, CTK_PUNCT, ";"));
    /* One extra CTK_EOF token follows the real tokens and *nout excludes it. */
    CHECK_EQ_INT(l.t[l.n].kind, CTK_EOF);
    CHECK_EQ_INT(l.t[l.n].n, 0);
    CHECK_EQ_INT(l.t[0].line, 1);
    CHECK_EQ_INT(l.t[0].file != NULL, 1);
    CHECK_EQ_STR(l.t[0].file, "t.h");
    lex_free(&l);

    /* A NULL file name falls back to the documented placeholder. */
    {
        Lexed e = lex_file("int x;", NULL);

        CHECK_EQ_STR(e.t[0].file, "<cinclude>");
        lex_free(&e);
    }

    /* Line numbers advance on newlines. */
    {
        Lexed e = lex("int a;\nint b;\n");

        CHECK_EQ_INT(e.n, 6);
        CHECK_EQ_INT(e.t[0].line, 1);
        CHECK_EQ_INT(e.t[3].line, 2);
        lex_free(&e);
    }
}

static void test_tok_helpers(void) {
    Lexed l = lex("alpha beta");

    CHECK(ctok_is(&l.t[0], "alpha"));
    CHECK(!ctok_is(&l.t[0], "alph"));
    CHECK(!ctok_is(&l.t[0], "alphaa"));
    CHECK(!ctok_is(NULL, "alpha"));
    CHECK_EQ_STR(ctok_kind_name(CTK_EOF), "end of input");
    CHECK_EQ_STR(ctok_kind_name(CTK_IDENT), "identifier");
    CHECK_EQ_STR(ctok_kind_name(CTK_KEYWORD), "keyword");
    CHECK_EQ_STR(ctok_kind_name(CTK_INT), "integer");
    CHECK_EQ_STR(ctok_kind_name(CTK_FLOAT), "float");
    CHECK_EQ_STR(ctok_kind_name(CTK_STRING), "string");
    CHECK_EQ_STR(ctok_kind_name(CTK_CHAR), "character");
    CHECK_EQ_STR(ctok_kind_name(CTK_PUNCT), "punctuator");
    CHECK_EQ_STR(ctok_kind_name(CTK_LINE), "line marker");
    CHECK_EQ_STR(ctok_kind_name(CTK_BAD), "unrecognised byte");
    lex_free(&l);
}

/* ----------------------------------------------------------- `>>` etc. */

static void test_shift_splitting(void) {
    /* A header that says `vector<int>>` must not lose the closing `>`: the
       lexer gives one `>>` token so nothing is silently swallowed. */
    Lexed l = lex("vector<int>> x;");

    CHECK_EQ_INT(l.n, 6);
    CHECK(tok_is(&l, 0, CTK_IDENT, "vector"));
    CHECK(tok_is(&l, 1, CTK_PUNCT, "<"));
    CHECK(tok_is(&l, 2, CTK_IDENT, "int"));
    CHECK(tok_is(&l, 3, CTK_PUNCT, ">>"));
    CHECK(tok_is(&l, 4, CTK_IDENT, "x"));
    CHECK(tok_is(&l, 5, CTK_PUNCT, ";"));
    lex_free(&l);

    /* `> >` stays two tokens; `>>=` is one; `<<` and `<=` are one each. */
    {
        Lexed e = lex("a > > b >>= c << d <= e");

        CHECK_EQ_INT(e.n, 10);
        CHECK(tok_is(&e, 1, CTK_PUNCT, ">"));
        CHECK(tok_is(&e, 2, CTK_PUNCT, ">"));
        CHECK(tok_is(&e, 4, CTK_PUNCT, ">>="));
        CHECK(tok_is(&e, 6, CTK_PUNCT, "<<"));
        CHECK(tok_is(&e, 8, CTK_PUNCT, "<="));
        lex_free(&e);
    }

    /* A long punctuator prefix is tried before the single character, and
       `ctok_is` compares the whole spelling. */
    {
        Lexed e = lex("... -> ++ -- && || += -= *= /= %= &= |= ^= == != ->* :: .* ##");

        CHECK_EQ_INT(e.n, 20);
        CHECK(tok_is(&e, 0, CTK_PUNCT, "..."));
        CHECK(tok_is(&e, 1, CTK_PUNCT, "->"));
        CHECK(tok_is(&e, 4, CTK_PUNCT, "&&"));
        CHECK(tok_is(&e, 5, CTK_PUNCT, "||"));
        CHECK(tok_is(&e, 19, CTK_PUNCT, "##"));
        CHECK(!ctok_is(&e.t[0], "...x"));
        lex_free(&e);
    }
}

/* ---------------------------------------------------------- line markers */

static void test_line_markers(void) {
    /* A plain marker sets the header's name and line for the text after it. */
    {
        Lexed l = lex("# 12 \"f.h\"\nint x;\n");

        CHECK_EQ_INT(l.n, 3);
        CHECK_EQ_STR(l.t[0].file, "f.h");
        CHECK_EQ_INT(l.t[0].line, 12);
        CHECK_EQ_INT(l.t[2].line, 12);
        lex_free(&l);
    }

    /* The marker's line number is the line of the next line, and following
       lines count up from it. */
    {
        Lexed l = lex("# 40 \"g.h\"\nint a;\nint b;\n");

        CHECK_EQ_INT(l.t[0].line, 40);
        CHECK_EQ_INT(l.t[3].line, 41);
        lex_free(&l);
    }

    /* Flags after the file name (`1 3 4`) are accepted and ignored, and a
       second marker switches file and line again. */
    {
        Lexed l = lex("# 1 \"a.h\"\nint a;\n# 90 \"b.h\" 1 3 4\nint b;\n");

        CHECK_EQ_INT(l.n, 6);
        CHECK_EQ_STR(l.t[0].file, "a.h");
        CHECK_EQ_INT(l.t[0].line, 1);
        CHECK_EQ_STR(l.t[3].file, "b.h");
        CHECK_EQ_INT(l.t[3].line, 90);
        lex_free(&l);
    }

    /* A file name containing spaces (a real system path such as
       "/Applications/Xcode .../usr/include/stdio.h") is kept whole. */
    {
        Lexed l = lex("# 7 \"/usr/include/my dir/x y.h\"\nint q;\n");

        CHECK_EQ_INT(l.n, 3);
        CHECK_EQ_STR(l.t[0].file, "/usr/include/my dir/x y.h");
        CHECK_EQ_INT(l.t[0].line, 7);
        lex_free(&l);
    }

    /* A marker with no file name keeps the current file and sets the line. */
    {
        Lexed l = lex("# 1 \"a.h\"\nint a;\n# 50\nint b;\n");

        CHECK_EQ_STR(l.t[3].file, "a.h");
        CHECK_EQ_INT(l.t[3].line, 50);
        lex_free(&l);
    }

    /* `#` that is not at the start of a line is an ordinary token, not a
       marker.  A `#pragma` line is a preprocessor directive that survives
       `cc -E`; it is dropped like a marker, not lexed as declaration tokens
       (ISS-209 F5). */
    {
        Lexed l = lex("x # 3");

        CHECK_EQ_INT(l.n, 3);
        CHECK(tok_is(&l, 1, CTK_PUNCT, "#"));
        CHECK(tok_is(&l, 2, CTK_INT, "3"));
        lex_free(&l);
    }
    {
        Lexed l = lex("#pragma once\nint x;\n");

        CHECK_EQ_INT(l.n, 3);
        CHECK(tok_is(&l, 0, CTK_IDENT, "int"));
        CHECK(tok_is(&l, 1, CTK_IDENT, "x"));
        CHECK_EQ_INT(l.t[0].line, 2);
        lex_free(&l);
    }
}

/* ------------------------------------------------------------- comments */

static void test_comments(void) {
    /* A stray single quote inside a comment is not a character constant. */
    {
        Lexed l = lex("/* don't */ int x; // it's\nint y;");

        CHECK_EQ_INT(l.n, 6);
        CHECK(tok_is(&l, 0, CTK_IDENT, "int"));
        CHECK(tok_is(&l, 1, CTK_IDENT, "x"));
        CHECK(tok_is(&l, 2, CTK_PUNCT, ";"));
        CHECK(tok_is(&l, 3, CTK_IDENT, "int"));
        CHECK(tok_is(&l, 4, CTK_IDENT, "y"));
        CHECK_EQ_INT(l.t[3].line, 2);
        lex_free(&l);
    }

    /* A block comment that spans lines advances the line number. */
    {
        Lexed l = lex("/* a\nb */\nint z;");

        CHECK_EQ_INT(l.n, 3);
        CHECK_EQ_INT(l.t[0].line, 3);
        lex_free(&l);
    }

    /* An unterminated block comment consumes the rest of the input and the
       lexer still terminates. */
    {
        Lexed l = lex("int x; /* open to the end");

        CHECK_EQ_INT(l.n, 3);
        lex_free(&l);
    }
}

/* ----------------------------------------------------- strings and chars */

static void test_string_char_literals(void) {
    Lexed l = lex("\"abc\" \"a\\tb\\n\" \"\\x41\\101\" 'a' '\\n' '\\0' '\\'' '\\\\'");

    /* "abc" */
    CHECK(tok_is(&l, 0, CTK_STRING, NULL));
    CHECK_EQ_INT(l.t[0].slen, 3);
    CHECK(l.t[0].sval && l.t[0].sval[0] == 'a' && l.t[0].sval[2] == 'c');
    /* "a\tb\n" */
    CHECK_EQ_INT(l.t[1].slen, 4);
    CHECK(l.t[1].sval && l.t[1].sval[0] == 'a' && l.t[1].sval[1] == '\t' &&
          l.t[1].sval[2] == 'b' && l.t[1].sval[3] == '\n');
    /* "\x41\101" */
    CHECK_EQ_INT(l.t[2].slen, 2);
    CHECK(l.t[2].sval && l.t[2].sval[0] == 'A' && l.t[2].sval[1] == 'A');
    /* 'a', '\n', '\0', '\'', '\\' */
    CHECK_EQ_INT(l.t[3].kind, CTK_CHAR);
    CHECK_EQ_U64(l.t[3].ival, 'a');
    CHECK_EQ_U64(l.t[4].ival, '\n');
    CHECK_EQ_U64(l.t[5].ival, 0);
    CHECK_EQ_U64(l.t[6].ival, '\'');
    CHECK_EQ_U64(l.t[7].ival, '\\');
    CHECK_EQ_INT(l.n, 8);
    lex_free(&l);

    /* An encoding prefix binds to the string: the token's spelling includes
       it and the decoded bytes are the literal's. */
    {
        Lexed e = lex("L\"w\" u8\"x\" U\"y\" u\"z\"");

        CHECK_EQ_INT(e.n, 4);
        CHECK(tok_is(&e, 0, CTK_STRING, "L\"w\""));
        CHECK_EQ_INT(e.t[0].slen, 1);
        CHECK(tok_is(&e, 1, CTK_STRING, "u8\"x\""));
        CHECK_EQ_INT(e.t[1].slen, 1);
        CHECK(tok_is(&e, 2, CTK_STRING, "U\"y\""));
        CHECK(tok_is(&e, 3, CTK_STRING, "u\"z\""));
        lex_free(&e);
    }

    /* Adjacent string literals stay two tokens (concatenation is not the
       lexer's job); `sizeof` counts both. */
    {
        Lexed e = lex("\"a\" \"b\"");

        CHECK_EQ_INT(e.n, 2);
        CHECK(tok_is(&e, 0, CTK_STRING, NULL));
        CHECK(tok_is(&e, 1, CTK_STRING, NULL));
        lex_free(&e);
    }

    /* An unterminated literal stops at the end of its line and the next line
       is lexed normally. */
    {
        Lexed e = lex("\"abc\nint x;");

        CHECK_EQ_INT(e.n, 4);
        CHECK_EQ_INT(e.t[0].kind, CTK_STRING);
        CHECK_EQ_INT(e.t[0].slen, 3);
        CHECK(tok_is(&e, 1, CTK_IDENT, "int"));
        lex_free(&e);
    }
}

/* -------------------------------------------------------------- numbers */

static void test_numbers(void) {
    Lexed l = lex("0x1fUL 077 0b1010 0x1p3 1.5e+3 .5 4294967296 0xffffffffffffffffffffffff");

    CHECK(tok_is(&l, 0, CTK_INT, "0x1fUL"));
    CHECK_EQ_U64(l.t[0].ival, 31);
    CHECK_EQ_INT(l.t[0].flags, CTF_LONG | CTF_UNSIGNED);

    CHECK(tok_is(&l, 1, CTK_INT, "077"));
    CHECK_EQ_U64(l.t[1].ival, 63);

    CHECK(tok_is(&l, 2, CTK_INT, "0b1010"));
    CHECK_EQ_U64(l.t[2].ival, 10);

    CHECK(tok_is(&l, 3, CTK_FLOAT, "0x1p3"));
    CHECK(tok_is(&l, 4, CTK_FLOAT, "1.5e+3"));
    /* C99 6.4.4.2: `.5` is a floating constant: a pp-number whose `.` comes
       before any digit. */
    CHECK(tok_is(&l, 5, CTK_FLOAT, ".5"));

    CHECK(tok_is(&l, 6, CTK_INT, "4294967296"));
    CHECK_EQ_U64(l.t[6].ival, 4294967296ull);
    CHECK_EQ_INT(l.t[6].flags, 0);

    /* A value that does not fit 64 bits is flagged, never wrapped silently. */
    CHECK(tok_is(&l, 7, CTK_INT, "0xffffffffffffffffffffffff"));
    CHECK((l.t[7].flags & CTF_OVERFLOW) != 0);
    CHECK_EQ_INT(l.n, 8);
    lex_free(&l);

    /* Suffix combinations: LL, ULL, and a value above INT64_MAX is marked
       unsigned so an ICE takes the unsigned usual conversions. */
    {
        Lexed e = lex("1LL 2ULL 3lu 0xffffffffffffffff");

        CHECK((e.t[0].flags & CTF_LLONG) != 0);
        CHECK((e.t[0].flags & CTF_UNSIGNED) == 0);
        CHECK((e.t[1].flags & CTF_LLONG) != 0);
        CHECK((e.t[1].flags & CTF_UNSIGNED) != 0);
        CHECK_EQ_INT(e.t[2].flags, CTF_LONG | CTF_UNSIGNED);
        CHECK_EQ_U64(e.t[3].ival, 0xffffffffffffffffull);
        CHECK((e.t[3].flags & CTF_UNSIGNED) != 0);
        CHECK((e.t[3].flags & CTF_OVERFLOW) == 0);
        lex_free(&e);
    }

    /* A `.` that is not followed by a digit is punctuation, not a number. */
    {
        Lexed e = lex("s.x");

        CHECK_EQ_INT(e.n, 3);
        CHECK(tok_is(&e, 1, CTK_PUNCT, "."));
        lex_free(&e);
    }
}

/* ------------------------------------------------- bytes the lexer rejects */

static void test_bad_bytes(void) {
    /* `@` and a backtick are not C tokens: each becomes a CTK_BAD token with
       its own spelling, and lexing continues. */
    Lexed l = lex("int @ x ` y;");

    CHECK_EQ_INT(l.n, 6);
    CHECK(tok_is(&l, 1, CTK_BAD, "@"));
    CHECK(tok_is(&l, 2, CTK_IDENT, "x"));
    CHECK(tok_is(&l, 3, CTK_BAD, "`"));
    CHECK(tok_is(&l, 4, CTK_IDENT, "y"));
    CHECK_EQ_INT(l.t[1].n, 1);
    lex_free(&l);
}

/* ----------------------------------------------------------------- digraphs */

static void test_digraphs(void) {
    /* C99 6.4.6p2: `<:` is an alternative spelling of `[`, `%:` of `#`,
       `<%` of `{` and so on.  The C compiler's `-E` output keeps them
       (gcc -E prints `int a<:3:>;` unchanged), so a header written that way
       reaches this lexer with the digraph form and is lexed as the primary
       punctuator. */
    Lexed l = lex("int a<:3:>;");

    CHECK(tok_is(&l, 2, CTK_PUNCT, "["));
    CHECK(tok_is(&l, 4, CTK_PUNCT, "]"));
    lex_free(&l);

    /* Every digraph spelling is one punctuator, never a crash. */
    {
        Lexed e = lex("<% %: %> <: :>");

        CHECK_EQ_INT(e.n, 5);
        CHECK(tok_is(&e, 0, CTK_PUNCT, "{"));
        CHECK(tok_is(&e, 1, CTK_PUNCT, "#"));
        CHECK(tok_is(&e, 2, CTK_PUNCT, "}"));
        CHECK(tok_is(&e, 3, CTK_PUNCT, "["));
        CHECK(tok_is(&e, 4, CTK_PUNCT, "]"));
        lex_free(&e);
    }
}


/* F5 (ISS-209): gcc keeps `#pragma GCC diagnostic push` in its preprocessed
   output.  A pragma line is a directive, not tokens for the parser; it is
   dropped as a whole like a line marker, and the line numbers after it are
   unchanged. */
static void test_pragma_lines(void) {
    Lexed l = lex("#pragma GCC diagnostic push\nint x;\n#pragma GCC diagnostic pop\nint y;\n");

    CHECK_EQ_INT(l.n, 6);
    CHECK(tok_is(&l, 0, CTK_IDENT, "int"));
    CHECK(tok_is(&l, 1, CTK_IDENT, "x"));
    CHECK_EQ_INT(l.t[1].line, 2);
    CHECK(tok_is(&l, 3, CTK_IDENT, "int"));
    CHECK(tok_is(&l, 4, CTK_IDENT, "y"));
    CHECK_EQ_INT(l.t[4].line, 4);
    lex_free(&l);

    /* `#pragma` needs a word boundary: `#pragmatic` is not a pragma, and a
       `#` inside a line is still the punctuator it was. */
    {
        Lexed e = lex("x #pragma\n");

        CHECK_EQ_INT(e.n, 3);
        CHECK(tok_is(&e, 0, CTK_IDENT, "x"));
        CHECK(tok_is(&e, 1, CTK_PUNCT, "#"));
        CHECK(tok_is(&e, 2, CTK_IDENT, "pragma"));
        lex_free(&e);
    }
    {
        Lexed e = lex("#pragmatic int x;\n");

        CHECK(tok_is(&e, 0, CTK_PUNCT, "#"));
        CHECK(tok_is(&e, 1, CTK_IDENT, "pragmatic"));
        lex_free(&e);
    }
}

int main(void) {
    test_basic_tokens();
    test_tok_helpers();
    test_shift_splitting();
    test_line_markers();
    test_comments();
    test_string_char_literals();
    test_numbers();
    test_bad_bytes();
    test_digraphs();
    test_pragma_lines();
    TEST_MAIN_END()
}
