// source: refs/rust/src/llvm-project/clang/test/C/C99/n636.c
// tags: conformance c99 c2x
// review: ok
// c-note: upstream is -verify for WG14 N636 (remove implicit function
// declaration): test() calls the undeclared frobble(), an expected
// error in C99 mode and an undeclared-identifier error in C2x mode.
// SafeC has no implicit declarations, so the ok_ file is made well
// formed while keeping the shape: frobble is a declared stub
// frobble636 returning the distinct code 21, and test636 keeps the
// bare call. fn main() -> i32 is added (upstream C has none) and
// verifies the stub call ran.
fn frobble636() -> i32 { return 21; }

fn test636() -> i32 {
    return frobble636();
}

fn main() -> i32 {
    if (test636() != 21) { return 1; }
    return 0;
}
