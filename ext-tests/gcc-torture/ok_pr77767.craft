// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr77767.c
// tags: portable c99 needs-libc
// c-note: the VLA parameters int b[a++] and int d[c++] are
// c-note: concretised to ptr i32 (the sizes are unused in the
// c-note: body); the a++/c++ side effects on the parameters
// c-note: are performed at entry, as in C.
extern "C" {
    fn abort() -> void;
}
fn foo(var a: i32, b: ptr i32, var c: i32, d: ptr i32) -> void {
    a += 1;
    c += 1;
    if (a != 2 || c != 2) {
        abort();
    }
}
fn main() -> i32 {
    var e: [10]i32 = [0, ..];
    foo(1, ((&e[0]) as ptr i32), 1, ((&e[0]) as ptr i32));
    return 0;
}
