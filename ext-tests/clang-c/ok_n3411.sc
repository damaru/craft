// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3411.c
// tags: conformance c2y
// review: fixed x3411 made const (ISS-173)
// c-note: upstream is -verify=good with a -Wnewline-eof run: a file
// ending without a final newline is fine in C2y/C23, with one
// declaration `int x;` and an expected-warning for the missing
// newline. SafeC source needs no such diagnostic shape; the file
// keeps the single global x (as x3411, zero-initialised since SafeC
// needs a value) and drops the no-newline warning site. main is
// added (C has none) and checks x3411 is 0.
const x3411: i32 = 0;
fn main() -> i32 {
    if (x3411 != 0) { return 1; }
    return 0;
}
