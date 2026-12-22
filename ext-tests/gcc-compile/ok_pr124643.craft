// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr124643.c
// tags: portable c89
// c-note: The int predicate (a & 2) != 0 && a & 1 becomes a bool cast
// c-note: as i32; b[...] reads/writes (global ptr b) are inside unsafe.
var a: i32 = 0;
var b: ptr c_char = null;
fn c(a: i32) -> void {
    var d: i32 = (((a & 2) != 0) && ((a & 1) != 0)) as i32;
    while (true) {
        if (a != 0) {
            unsafe {
                b[((1 ^ d) as usize)] = b[d as usize];
            }
        }
    }
}
