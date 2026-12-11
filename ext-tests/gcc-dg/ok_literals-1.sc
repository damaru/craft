// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/literals-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (traditional cpp); tests that (what looks like)
// c-note: comments are not recognized in literals and that quotes
// c-note: within quotes do not confuse the preprocessor. SafeC has no
// c-note: preprocessor, so the '#if '\"' != '\"'' and "#if !'\\''"
// c-note: guards resolve by hand to false (both sides equal) and drop,
// c-note: leaving their dg-bogus #error bodies uncompiled. The
// c-note: const char *str1/str2 become str values; str[i] is a u8, so
// c-note: the character comparisons use as usize casts (str1 is "/*"
// c-note: plus the NUL terminator, str2 is "'" plus the terminator).
// c-note: abort() is declared extern "C" (as in ok_builtin-macro-1.sc).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    const str1: str = "/*";
    const str2: str = "'";
    if ((str1[0] as usize) != ('/' as usize) || (str1[1] as usize) != ('*' as usize) || (str1[2] as usize) != 0) {
        abort();
    }
    if ((str2[0] as usize) != ('\'' as usize) || (str2[1] as usize) != 0) {
        abort();
    }
    return 0;
}
