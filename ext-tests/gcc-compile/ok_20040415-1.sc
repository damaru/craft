// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040415-1.c
// tags: portable c89 needs-libc
// c-note: parameter named type (reserved in SafeC) renamed ty.
// c-note: *type++ sequenced: read, then step, inside unsafe.
// c-note: ty is a var parameter (the body steps it).
use ct = cinclude("ctype.h");
fn f(var ty: ptr const c_char) -> i32 {
    var ch: c_uchar = 0 as c_uchar;
    unsafe {
        ch = (*ty) as c_uchar;
        ty = ty + 1;
    }
    return ct.isdigit(ch as c_int) as i32;
}
