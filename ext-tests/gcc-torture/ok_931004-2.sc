// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SafeC has no user-defined variadic functions or va_arg, and
// c-note: stdarg.h is not supported; the single call is rewritten with
// c-note: a concrete f(n, x, y, z, l) signature packing the struct
// c-note: arguments into a [3]Tiny array that f_impl consumes in the
// c-note: same loop, followed by the trailing long check.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: i32 }
fn f_impl(n: i32, ap: ptr Tiny, l: c_long) -> void {
    var i: i32 = 0;
    unsafe {
        while (i < n) {
            var xv: Tiny = ap[i as usize];
            if (xv.c != (i + 10)) {
                abort();
            }
            i += 1;
        }
        if (l != (123 as c_long)) {
            abort();
        }
    }
}
fn f(n: i32, x: Tiny, y: Tiny, z: Tiny, l: c_long) -> void {
    var args: [3]Tiny = [x, y, z];
    unsafe {
        f_impl(n, (&args[0]) as ptr Tiny, l);
    }
}
fn main() -> i32 {
    var xa: [3]Tiny = [Tiny { c: 0 }, Tiny { c: 0 }, Tiny { c: 0 }];
    xa[0].c = 10;
    xa[1].c = 11;
    xa[2].c = 12;
    f(3, xa[0], xa[1], xa[2], 123 as c_long);
    exit(0);
    return 0;
}
