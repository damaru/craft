// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr117358.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The bogus const attribute on snprintf is dropped and the
// c-note: declaration comes from cinclude stdio.h. __SIZE_TYPE__ is
// c-note: usize. &a (var global) is taken inside unsafe.
use io = cinclude("stdio.h");
var a: c_char = 0;
fn foo(d: c_long) -> c_long {
    var ap: ptr c_char = null;
    unsafe {
        ap = (&a) as ptr c_char;
    }
    var n: c_int = io.snprintf(ap, d as usize, "");
    return n as c_long;
}
fn bar() -> i32 {
    return (foo(1) as i32);
}
