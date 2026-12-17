// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nest-stdar-1.c
// tags: portable c89 needs-libc
// c-note: the nested variadic function f (va_start/va_arg over one double
// c-note: argument) is concretized to a plain fn taking that double; the
// c-note: nested-function and <stdarg.h> machinery is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fv(x: i32, a: f64) -> f64 {
    if (x == 1) {
        return a;
    }
    return a;
}
fn main() -> i32 {
    if (fv(1, 1.0) != 1.0) {
        abort();
    }
    exit(0);
    return 0;
}
