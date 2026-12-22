// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78586.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_sprintf becomes a plain sprintf extern call; the
// c-note: format literal becomes a c_char array.
extern "C" {
    fn abort() -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
}
fn foo(x: c_ulong) -> void {
    var a: [30]c_char = [0, ..];
    var fmt: [4]c_char = ['%' as c_char, 'l' as c_char, 'u' as c_char, 0 as c_char];
    var b: c_ulong = sprintf((&a[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, x) as c_ulong;
    if (b != 4 as c_ulong) {
        abort();
    }
}
fn main() -> i32 {
    foo(1000 as c_ulong);
    return 0;
}
