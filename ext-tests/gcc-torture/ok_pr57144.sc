// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57144.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. 0x100000000LL is
// c-note: composed as 65536 * 65536 in c_longlong (the literal is
// c-note: rejected, E313). The ternary becomes an if expression.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: i32) -> void {
    var z: i32 = if (a > 0) { a } else { -a };
    var x: c_longlong = z as c_longlong;
    var big: c_longlong = (65536 as c_longlong) * (65536 as c_longlong);
    if (x > big) {
        abort();
    } else {
        exit(0);
    }
}
fn main() -> i32 {
    foo(1);
    return 0;
}
