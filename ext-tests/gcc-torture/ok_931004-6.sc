// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-6.c
// tags: portable c89 needs-libc needs-cpp
// c-note: no variadic functions or va_arg in SafeC; f takes the three
// c-note: structs as an array plus the trailing long and keeps the loop and
// c-note: the two field checks; stdarg.h is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_short, d: c_short }
fn f(n: i32, xs: [3]Tiny, l: c_long) -> void {
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) {
        var x: Tiny = xs[i as usize];
        if (x.c != ((i + 10) as c_short)) {
            abort();
        }
        if (x.d != ((i + 20) as c_short)) {
            abort();
        }
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var x: [3]Tiny = [Tiny { c: 0, d: 0 }, ..];
    x[0].c = 10 as c_short;
    x[1].c = 11 as c_short;
    x[2].c = 12 as c_short;
    x[0].d = 20 as c_short;
    x[1].d = 21 as c_short;
    x[2].d = 22 as c_short;
    f(3, x, 123 as c_long);
    exit(0);
    return 0;
}
