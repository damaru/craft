// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920908-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: va_list/va_arg over struct T rewritten for the concrete call:
// c-note: the two variadic structs become explicit params a0/a1 taken
// c-note: in order, as va_arg would deliver them.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct T { A: i32 }
fn f(x: i32, a0: T, a1: T) -> T {
    var xv: T = a0;
    if (xv.A != 10) { abort(); }
    xv = a1;
    if (xv.A != 20) { abort(); }
    return xv;
}
fn main() -> i32 {
    var X: T = T { A: 10 };
    var Y: T = T { A: 20 };
    var r: T = f(2, X, Y);
    exit(0);
    return 0;
}
