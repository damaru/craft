// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-4.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no user-defined variadic function or va_list/va_arg, so
// c-note: f takes the three structs as an array plus the trailing long and
// c-note: replays the same loop; stdarg.h is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_short }
fn f(n: i32, xs: [3]Tiny, l: c_long) -> void {
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) {
        var x: Tiny = xs[i as usize];
        if (x.c != ((i + 10) as c_short)) {
            abort();
        }
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var x: [3]Tiny = [Tiny { c: 0 }, ..];
    x[0].c = 10 as c_short;
    x[1].c = 11 as c_short;
    x[2].c = 12 as c_short;
    f(3, x, 123 as c_long);
    exit(0);
    return 0;
}
