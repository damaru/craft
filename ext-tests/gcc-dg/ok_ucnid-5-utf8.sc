// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-5-utf8.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess test (-pedantic) whose whole content is non-ASCII identifier tokens (plus dg-error digit-start tokens). SafeC source must be ASCII (the lexer rejects every non-ASCII byte with E100), so no token has a SafeC lexeme and nothing remains to translate.
fn main() -> i32 {
    return 0;
}
