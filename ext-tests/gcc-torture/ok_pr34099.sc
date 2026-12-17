// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34099.c
// tags: portable c89 needs-libc
// c-note: the uninitialized C local x is zero-initialized as SafeC
// c-note: requires an initializer; the call in main passes c = 0 so
// c-note: the result is 0 either way.
extern "C" {
    fn abort() -> void;
}
fn foo(b: i32, c: i32) -> i32 {
    var x: i32 = 0;
    if (b != 0) {
        return x & c;
    }
    return 1;
}
fn main() -> i32 {
    if (foo(1, 0) != 0) {
        abort();
    }
    return 0;
}
