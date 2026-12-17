// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23960.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the noreturn attribute on abort is dropped. d + n > d is
// c-note: evaluated inside unsafe into a bool.
use sl = cinclude("stdlib.h");
fn foo(d: ptr c_char, n: c_ulong) -> void {
    var cond: bool = false;
    unsafe {
        var e: ptr c_char = d + (n as usize);
        cond = e > d;
    }
    if (cond) {
        sl.abort();
    }
}
