// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-8.c
// tags: portable c89 needs-libc needs-cpp
// c-note: no variadic functions or va_arg in SafeC; f takes the three
// c-note: structs as an array plus the trailing long and keeps the loop;
// c-note: stdarg.h is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_char }
fn f(n: i32, xs: [3]Tiny, l: c_long) -> void {
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) {
        var x: Tiny = xs[i as usize];
        if (x.c != ((i + 10) as c_char)) {
            abort();
        }
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var x: [3]Tiny = [Tiny { c: 0 }, ..];
    x[0].c = 10 as c_char;
    x[1].c = 11 as c_char;
    x[2].c = 12 as c_char;
    f(3, x, 123 as c_long);
    exit(0);
    return 0;
}
