// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-6-utf8.c
// tags: portable needs-cpp c89
// skip: dg-do compile; nested macros (#define a b( / #define b(x) q) applied to int a<UTF-8 ª>); expand to a declaration whose identifier is q followed by a UCN character. SafeC source must be ASCII (the lexer rejects every non-ASCII byte with E100), so the resulting identifier has no SafeC lexeme and nothing remains to translate.
fn main() -> i32 {
    return 0;
}
