// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941014-1.c
// tags: portable c89
// c-note: K&R definition normalised (to is a var ptr c_char because
// c-note: the body steps it; length is i32). length * mult is computed
// c-note: in c_uint as in C and cast to the i32 shift count. *to++ is
// c-note: sequenced inside unsafe. The implicit-int return gains 0.
fn f(var to: ptr c_char) -> i32 {
    var wch: c_uint = 0;
    var length: i32 = 0;
    var tmp: c_uchar = 0;
    var mult: c_uint = 10;
    var shiftamt: i32 = ((length as c_uint) * mult) as i32;
    tmp = (wch >> shiftamt) as c_uchar;
    unsafe {
        *to = tmp as c_char;
        to = to + 1;
    }
    return 0;
}
