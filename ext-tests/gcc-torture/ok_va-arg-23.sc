// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-23.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so foo
// c-note: takes the sole trailing int (2 from the sole call) as a
// c-note: plain i32 parameter after the struct two argument.
struct two { x: c_long, y: c_long }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: i32, b: i32, c: i32, d: i32, e: i32, f: two, g: i32, v: i32) -> void {
    if (g != 1 || v != 2) {
        abort();
    }
    return;
}
fn main() -> i32 {
    var t: two = two { x: 0 as c_long, y: 0 as c_long };
    foo(0, 0, 0, 0, 0, t, 1, 2);
    return 0;
}
