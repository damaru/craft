// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090207-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32) -> i32 {
    var a: [32]i32 = [0, ..];
    a[1] = 3;
    a[0] = 1;
    a[i as usize] = 2;
    return a[0];
}
fn main() -> i32 {
    if (foo(0) != 2 || foo(1) != 1) {
        abort();
    }
    return 0;
}
