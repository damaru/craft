// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010209-1.c
// tags: portable c89
// c-note: the double-to-short conversion is an explicit as cast; the
// c-note: global write is inside unsafe.
var a: c_short = 0;
fn main() -> i32 {
    unsafe {
        a = 65535.0 as c_short;
    }
    return 0;
}