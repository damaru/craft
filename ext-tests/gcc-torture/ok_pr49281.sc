// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49281.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    return (x << 2) | 4;
}
fn bar(x: i32) -> i32 {
    return (x << 2) | 3;
}
fn main() -> i32 {
    if (foo(43) != 172 || foo(1) != 4 || foo(2) != 12) {
        abort();
    }
    if (bar(43) != 175 || bar(1) != 7 || bar(2) != 11) {
        abort();
    }
    return 0;
}
