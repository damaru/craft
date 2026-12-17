// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/lbug.c
// tags: portable c89
// c-note: x-- with its value used is sequenced through a temp; the global is
// c-note: read and written inside unsafe.
var x: c_longlong = 0;
fn main() -> i32 {
    var old: c_longlong = 0;
    unsafe {
        old = x;
        x = x - 1;
    }
    if (old != 0) {
        return 255;
    }
    return 0;
}
