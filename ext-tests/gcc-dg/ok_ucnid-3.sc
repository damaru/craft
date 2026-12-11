// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-3.c
// tags: portable needs-cpp c99
// skip: the test is token-pasting two UCNs (\u00aa and \u0531) into an identifier; SafeC source must be ASCII (the lexer rejects every non-ASCII byte with E100), so the pasted identifier has no SafeC lexeme and nothing remains to translate.
fn main() -> i32 {
    return 0;
}
