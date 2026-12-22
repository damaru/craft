// source: refs/c-testsuite/tests/single-exec/00159.c
// tags: portable c99 needs-libc needs-cpp
// review: fixed vfunc printed "qfunc()\n" instead of "a=%d\n"
// run: 9
// run: 16
// run: a=1234
// run: qfunc()
// c-note: zfunc calls the null function pointer ((void (*)(void))0)(); it
// is never called from main, as in C; the pointer-to-function type
// ptr (() -> void) accepts null and the call keeps the C spelling (*fp)();
// the void functions return void
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn myfunc(x: i32) -> i32 {
    return x * x;
}
fn vfunc(a: i32) -> void { unsafe {
    var r: c_int = printf("a=%d\n", a);
} }
fn qfunc() -> void { unsafe {
    var r: c_int = printf("qfunc()\n");
} }
fn zfunc() -> void { unsafe {
    var fp: ptr (() -> void) = null;
    (*fp)();
} }
fn main() -> i32 { unsafe {
    var r1: c_int = printf("%d\n", myfunc(3));
    var r2: c_int = printf("%d\n", myfunc(4));
    vfunc(1234);
    qfunc();
    return 0;
} }
