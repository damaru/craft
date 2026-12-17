// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980205.c
// tags: portable c99 needs-libc
// c-note: va_list/va_start/va_arg have no SafeC equivalent; the
// c-note: variadic call is concretised for its only call site,
// c-note: fdouble(1.0, 2.0), as a two-parameter fn.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn fdouble(one: f64, value: f64) -> void {
    if (one != 1.0 || value != 2.0) {
        abort();
    }
}
fn main() -> i32 {
    fdouble(1.0, 2.0);
    exit(0);
    return 0;
}
