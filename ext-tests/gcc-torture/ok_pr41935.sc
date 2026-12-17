// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41935.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the VLA struct S { int a; T b[n]; } and
// c-note: __builtin_offsetof are concretized: the offset of b is
// c-note: sizeof(int) == 4 and each int element is 4 bytes, so
// c-note: foo returns 4 + (n*i + j)*4 as c_long, and main's expected
// c-note: values use the same folded formula. The local typedefs are
// c-note: dropped with the VLA.
extern "C" {
    fn abort() -> void;
}
fn foo(n: i32, i: i32, j: i32) -> c_long {
    var off: i32 = 4 + ((n * i + j) * 4);
    return off as c_long;
}
fn main() -> i32 {
    var e1: i32 = 4 + ((5 * 2 + 3) * 4);
    var e2: i32 = 4 + ((5 * 5 + 5) * 4);
    if (foo(5, 2, 3) != (e1 as c_long)) {
        abort();
    }
    if (foo(5, 5, 5) != (e2 as c_long)) {
        abort();
    }
    return 0;
}
