// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000519-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no user-defined variadic functions or va_list/va_arg,
// c-note: and stdarg.h is not supported; the single call foo(1, 2, 3) is
// c-note: rewritten as foo(a, x, y) packing x, y into a [2]i32 array that
// c-note: bar reads through ptr i32 in the same do-while consume loop.
// c-note: b is initialized 0; the do-while becomes while(true) with the
// c-note: b > 10 test at the bottom.
extern "C" {
    fn abort() -> void;
}
fn bar(a: i32, ap: ptr i32) -> i32 {
    unsafe {
        var b: i32 = 0;
        var p: ptr i32 = ap;
        while (true) {
            b = *p;
            p = p + 1;
            if (!(b > 10)) {
                break;
            }
        }
        return a + b;
    }
}
fn foo(a: i32, x: i32, y: i32) -> i32 {
    var args: [2]i32 = [x, y];
    return bar(a, (&args[0]) as ptr i32);
}
fn main() -> i32 {
    if (foo(1, 2, 3) != 3) {
        abort();
    }
    return 0;
}
