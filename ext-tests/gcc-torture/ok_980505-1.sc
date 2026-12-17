// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980505-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the const attribute on the declaration of f is dropped; f is
// c-note: defined before main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: i32) -> i32 {
    return x;
}
fn main() -> i32 {
    var f1: i32 = 0;
    var f2: i32 = 0;
    var x: i32 = 0;
    x = 1;
    f1 = f(x);
    x = 2;
    f2 = f(x);
    if (f1 != 1 || f2 != 2) {
        abort();
    }
    exit(0);
    return 0;
}
