// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44942.c
// tags: portable c99 needs-libc gcc-ext
// c-note: va_arg/variadic forwarding has no SafeC form: each testN
// c-note: is concretized with one extra explicit parameter holding
// c-note: the single va_arg value main passes (1234 / 1234.0); long
// c-note: double maps to f64; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn test1(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: f64, v: i32) -> void {
    if (v != 1234) {
        abort();
    }
}
fn test2(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: f64, i: i32, j: f64, k: i32, l: f64, m: i32, n: f64, v: i32) -> void {
    if (v != 1234) {
        abort();
    }
}
fn test3(a: f64, b: f64, c: f64, d: f64, e: f64, f: f64, g: f64, h: f64, v: f64) -> void {
    if (v != 1234.0) {
        abort();
    }
}
fn test4(a: f64, b: f64, c: f64, d: f64, e: f64, f: f64, g: f64, h: f64, i: f64, j: f64, k: f64, l: f64, m: f64, n: f64, v: f64) -> void {
    if (v != 1234.0) {
        abort();
    }
}
fn main() -> i32 {
    test1(0, 0, 0, 0, 0, 0, 0, 0.0, 1234);
    test2(0, 0, 0, 0, 0, 0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 1234);
    test3(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1234.0);
    test4(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1234.0);
    return 0;
}
