// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070915-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the anonymous struct is named u2_s at file scope.
// c-note: __builtin___memset_chk is rewritten as libc memset via
// c-note: cinclude string.h; its object-size argument is dropped
// c-note: (len is 0 or 1 here, well under 15). The u2 global is a var;
// c-note: its buffer pointer and the memset are inside unsafe.
use st = cinclude("string.h");
struct u2_s {
    buf: [15]c_char
}
var u2: u2_s = u2_s { buf: [0, ..] };
fn test6() -> void {
    var p: ptr c_char = null;
    var bufp: ptr c_char = null;
    for (var len: i32 = 0; len < 2; len += 1) {
        unsafe {
            bufp = (&u2.buf[0 as usize]) as ptr c_char;
            p = st.memset(bufp as ptr void, 0, len as usize) as ptr c_char;
        }
        if (p != bufp) {
            return;
        }
    }
}
