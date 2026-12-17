// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strct-stdarg-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no variadic functions or va_arg; the single
// c-note: call f(3, x[0], x[1], x[2], (long)123) is concretized
// c-note: to f(n, xs: [3]Tiny_s, l: c_long) replaying the same
// c-note: loop and the trailing long check. struct tiny is
// c-note: renamed Tiny_s; char fields compare as i32.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny_s { c: c_char, d: c_char, e: c_char, f: c_char, g: c_char }
fn f(n: i32, xs: [3]Tiny_s, l: c_long) -> void {
    for (var i: i32 = 0; i < n; i += 1) {
        var x: Tiny_s = xs[i as usize];
        if ((x.c as i32) != i + 10) {
            abort();
        }
        if ((x.d as i32) != i + 20) {
            abort();
        }
        if ((x.e as i32) != i + 30) {
            abort();
        }
        if ((x.f as i32) != i + 40) {
            abort();
        }
        if ((x.g as i32) != i + 50) {
            abort();
        }
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var xs: [3]Tiny_s = [Tiny_s { c: 0 as c_char, d: 0 as c_char, e: 0 as c_char, f: 0 as c_char, g: 0 as c_char }, Tiny_s { c: 0 as c_char, d: 0 as c_char, e: 0 as c_char, f: 0 as c_char, g: 0 as c_char }, Tiny_s { c: 0 as c_char, d: 0 as c_char, e: 0 as c_char, f: 0 as c_char, g: 0 as c_char }];
    xs[0].c = 10 as c_char;
    xs[1].c = 11 as c_char;
    xs[2].c = 12 as c_char;
    xs[0].d = 20 as c_char;
    xs[1].d = 21 as c_char;
    xs[2].d = 22 as c_char;
    xs[0].e = 30 as c_char;
    xs[1].e = 31 as c_char;
    xs[2].e = 32 as c_char;
    xs[0].f = 40 as c_char;
    xs[1].f = 41 as c_char;
    xs[2].f = 42 as c_char;
    xs[0].g = 50 as c_char;
    xs[1].g = 51 as c_char;
    xs[2].g = 52 as c_char;
    f(3, xs, 123 as c_long);
    exit(0);
    return 0;
}
