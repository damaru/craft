// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20081112-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: limits.h dropped; INT_MIN written as 0 - 2147483647 - 1. noinline
// c-note: dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(a: i32) -> void {
    var imn: i32 = 0 - 2147483647 - 1;
    var b: i32 = (a - 1) + imn;
    if (b != imn) {
        abort();
    }
    return;
}
fn main() -> i32 {
    foo(1);
    return 0;
}
