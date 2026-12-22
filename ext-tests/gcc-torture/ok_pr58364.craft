// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58364.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the ternary becomes an if expression, and the
// c-note: (a > c == (b = 0)) argument is sequenced with b = 0
// c-note: done explicitly in unsafe. __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 1;
var b: i32 = 0;
var c: i32 = 0;
fn foo(x: i32) -> i32 {
    return if (x < 0) { 1 } else { x };
}
fn main() -> i32 {
    var arg: i32 = 0;
    unsafe {
        b = 0;
        var gt: i32 = if (a > c) { 1 } else { 0 };
        arg = if (gt == b) { 1 } else { 0 };
    }
    if (foo(arg) != 0) {
        abort();
    }
    return 0;
}
