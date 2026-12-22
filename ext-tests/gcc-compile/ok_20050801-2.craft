// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050801-2.c
// tags: portable c89 gcc-ext
// c-note: __inline becomes plain fn. The VLA struct member t[i]
// c-note: is concretized to a fixed [1]i32 member and sizeof of
// c-note: the element type is spelled sizeof(i32); the i-- inside
// c-note: the C sizeof operand is dropped with the concretization.
fn f(i: i32) -> i32 {
    var t: [1]i32 = [0];
    return sizeof(i32) as i32;
}
fn g(i: i32) -> i32 {
    return f(i);
}
