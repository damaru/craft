// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-4.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess test whose whole content is UCN identifier tokens (plus \u00AB/\u00B6 dg-errors and digit tokens). SafeC source must be ASCII (the lexer rejects every non-ASCII byte with E100), so no token has a SafeC lexeme and nothing remains to translate.
fn main() -> i32 {
    return 0;
}
