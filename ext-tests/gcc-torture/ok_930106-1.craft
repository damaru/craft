// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930106-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if defined (STACK_SIZE) resolved to the else branch
// c-note: (DUMMY_SIZE 399999), written as an array-length literal
// c-note: because a usize const of that value is E313; K&R g()
// c-note: normalized to () -> f64.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g() -> f64 {
    return 1.0;
}
fn f() -> f64 {
    var dummy: [399999]c_char = [0, ..];
    var f1: f64 = g();
    var f2: f64 = g();
    var f3: f64 = g();
    return f1 + f2 + f3;
}
fn main() -> i32 {
    if (f() != 3.0) {
        abort();
    }
    exit(0);
    return 0;
}
