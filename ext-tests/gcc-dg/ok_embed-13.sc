// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-13.c
// tags: portable needs-cpp needs-libc c23
// c-note: dg-do run -std=c23 -Wunused-value; a is
// #embed __FILE__ limit(128) (the first 128 bytes of embed-13.c);
// foo(...) walks a va_list comparing each int argument to a[i];
// main calls foo with the same 128 embed bytes, then
// b = (c = 2 * <byte0>, <bytes1..126>, <byte127> + 6) - the comma
// expression discards the middle (dg-warning). SafeC has no
// preprocessor, no #embed and no variadic definitions ("a variadic
// function must be foreign", E114), so the embeds are hand-expanded
// to decimal byte values, a is var (item-level const arrays hit
// E601), foo takes [128]i32 (bytes widened with as i32) and keeps
// its loop, and the (c = ..., ..., +6) comma form is sequenced:
// c = 2 * a[0] first, then b = a[127] + 6. __builtin_abort is
// abort(). va_list/va_start/va_arg/va_end have no SafeC spelling
// and are dropped with the variadic shape.
extern "C" {
    fn abort() -> void;
}
var a: [128]c_uchar = [47, 42, 32, 123, 32, 100, 103, 45, 100, 111, 32, 114, 117, 110, 32, 125, 32, 42, 47, 10, 47, 42, 32,
123, 32, 100, 103, 45, 111, 112, 116, 105, 111, 110, 115, 32, 34, 45, 115, 116, 100, 61, 99, 50, 51,
32, 45, 87, 117, 110, 117, 115, 101, 100, 45, 118, 97, 108, 117, 101, 34, 32, 125, 32, 42, 47, 10,
10, 35, 105, 110, 99, 108, 117, 100, 101, 32, 60, 115, 116, 100, 97, 114, 103, 46, 104, 62, 10, 10,
99, 111, 110, 115, 116, 32, 117, 110, 115, 105, 103, 110, 101, 100, 32, 99, 104, 97, 114, 32, 97,
91, 93, 32, 61, 32, 123, 10, 32, 32, 35, 101, 109, 98, 101, 100, 32, 95, 95];
var b: i32 = 0;
var c: i32 = 0;
fn foo(xs: [128]i32) -> i32 {
    for (var i: i32 = 0; i < 128; i += 1) {
        if (xs[i as usize] != a[i as usize] as i32) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var args: [128]i32 = [0, ..];
    for (var i: i32 = 0; i < 128; i += 1) {
        args[i as usize] = a[i as usize] as i32;
    }
    if (foo(args) != 0) {
        abort();
    }
    c = 2 * (a[0] as i32);
    b = (a[127] as i32) + 6;
    if (b != (a[127] as i32) + 6 || c != 2 * (a[0] as i32)) {
        abort();
    }
    return 0;
}
