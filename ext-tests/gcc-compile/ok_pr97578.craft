// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97578.c
// tags: portable c89 needs-libc
// c-note: the hand declaration of printf (variadic) is
// c-note: replaced by cinclude stdio.h; the global a is read
// c-note: inside unsafe.
use io = cinclude("stdio.h");
var a: i32 = 0;
fn b(c: i32) -> void {
    if (c != 0) {
        var av: i32 = 0;
        unsafe {
            av = a;
        }
        io.printf("%d", av);
    }
}
fn e() -> void {
    var d: i32 = 0;
    b(d);
}
