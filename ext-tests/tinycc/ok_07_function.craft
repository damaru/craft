// source: refs/tinycc/tests/tests2/07_function.c
// tags: portable c89 needs-libc
// run: 9
// run: 16
// run: a=1234
// run: qfunc()
// c-note: ((void (*)(void))0)() in zfunc is spelled as a call
// c-note: through a null fn pointer variable; zfunc is never called.
use io = cinclude("stdio.h");
fn myfunc(x: i32) -> i32 {
    return x * x;
}
fn vfunc(a: i32) -> void {
    io.printf("a=%d\n", a);
}
fn qfunc() -> void {
    io.printf("qfunc()\n");
}
fn zfunc() -> void {
    var f: () -> void = null;
    f();
}
fn main() -> i32 {
    io.printf("%d\n", myfunc(3));
    io.printf("%d\n", myfunc(4));
    vfunc(1234);
    qfunc();
    return 0;
}
