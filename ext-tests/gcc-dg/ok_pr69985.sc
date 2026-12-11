// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr69985.c
// tags: portable needs-cpp c99
// c-note: dg-options -Wformat warning (printf %llu with no argument) kept verbatim; SafeC checker does not format-check. main added (compile-only file).
use io = cinclude("stdio.h");
fn test_fn() -> void {
}
fn main() -> i32 {
    io.printf("%llu01233456789012334567890123345678901233456789012334567890123345678901233456789012334567890123345678901233456789012334567890123345678901233456789");
    return 0;
}
