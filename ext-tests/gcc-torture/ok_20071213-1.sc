// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071213-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so h takes
// c-note: the two trailing int arguments concretely (3,4 from f1 and
// c-note: 9,10 from f2) and f1/f2 take them as extra named parameters;
// c-note: <stdarg.h> is dropped; switch becomes match.
extern "C" {
    fn abort() -> void;
}
fn h(x: i32, a: i32, b: i32) -> void {
    match (x) {
        1 => {
            if (a != 3 || b != 4) {
                abort();
            }
        }
        5 => {
            if (a != 9 || b != 10) {
                abort();
            }
        }
        default => {
            abort();
        }
    }
}
fn f1(i: i32, j: c_longlong, a: i32, b: i32) -> void {
    h(i, a, b);
    if (i != 1 || j != (2 as c_longlong)) {
        abort();
    }
}
fn f2(i: i32, j: i32, k: i32, l: c_longlong, a: i32, b: i32) -> void {
    h(i, a, b);
    if (i != 5 || j != 6 || k != 7 || l != (8 as c_longlong)) {
        abort();
    }
}
fn main() -> i32 {
    f1(1, 2 as c_longlong, 3, 4);
    f2(5, 6, 7, 8 as c_longlong, 9, 10);
    return 0;
}
