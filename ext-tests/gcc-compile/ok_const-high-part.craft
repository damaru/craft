// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/const-high-part.c
// tags: portable c89 gcc-ext
// c-note: inline is dropped. char *buf/int buflen become var globals
// c-note: read and written inside unsafe; the buf[length] store and
// c-note: the length index conversion are inside unsafe too.
// c-note: 0x7fffffff is spelled 2147483647. The dg lines are dropped.
var buf: ptr c_char = null;
var buflen: i32 = 0;
fn sub(length: i32) -> i32 {
    var bl: i32 = 0;
    unsafe {
        bl = buflen;
    }
    if (length <= bl) {
        unsafe {
            buf[length as usize] = 0 as c_char;
        }
    }
    return 0;
}
fn sub2() -> i32 {
    return sub(2147483647);
}
