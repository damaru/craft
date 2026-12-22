// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46461.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset is rewritten as memset from cinclude
// c-note: string.h (incidental builtin). c[7] = 0xff is the byte -1
// c-note: as c_char. c + 8 pointer arithmetic is inside unsafe.
use sl = cinclude("string.h");
fn foo(c: ptr c_char) -> void {
    var neg1: c_char = -1;
    var cp: ptr void = null;
    unsafe {
        c[7 as usize] = neg1;
        cp = (c + 8) as ptr void;
    }
    sl.memset(cp, 255, 8);
}
