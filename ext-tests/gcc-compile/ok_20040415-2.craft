// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040415-2.c
// tags: portable c89 needs-libc
// c-note: *type++ sequenced: read, then step, inside unsafe.
// c-note: ty is a var parameter (the body steps it). isascii is not
// c-note: in the cinclude ctype.h set, so it is declared extern.
extern "C" {
    fn isascii(c: c_int) -> c_int;
}
fn f1(var ty: ptr const c_char) -> i32 {
    var ch: c_uchar = 0 as c_uchar;
    unsafe {
        ch = (*ty) as c_uchar;
        ty = ty + 1;
    }
    return isascii(ch as c_int) as i32;
}
