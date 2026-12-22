// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste7.c
// tags: portable needs-cpp c99
// c-note: dg-do run; D_2=1,2, C_2(X,I0,I1)=X##_a=I0,X##_b=I1,
// c-note: B_2(X,I)=C_2(X,I), A(N,X)=B##N(X,D##N) hand-resolved:
// c-note: A(2,x) expands to x_a = 1, x_b = 2, written out directly.
// c-note: abort/exit are hand externs.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var x_a: c_int = 0;
var x_b: c_int = 0;
fn main() -> i32 {
    x_a = 1;
    x_b = 2;
    if ((x_a != 1) || (x_b != 2)) {
        abort();
    }
    exit(0);
    return 0;
}
